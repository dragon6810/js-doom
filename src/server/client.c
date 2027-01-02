#include "client.h"

#include <assert.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <time.h>

int net_recv_disconnect(int *dc_out);

#include "command.h"
#include "info.h"
#include "level.h"
#include "net.h"
#include "netchan.h"
#include "player.h"
#include "rand.h"
#include "round.h"
#include "server.h"
#include "snd.h"
#include "wad.h"

client_t *commandclient = NULL;

gamestate_t dummystate = {};

client_t clients[MAX_CLIENT] = {};
boardinfo_t leaderboard[MAX_CLIENT] = {};

static void updategamestate(client_t* cl)
{
    int i;

    int index;
    gamestate_t *gs;

    index = cl->chan.outseq % GAMESTATE_WINDOW;
    gs = &cl->gamestates[index];
    gs->maxmobj = mobjmax;
    for(i=0; i<=mobjmax; i++)
        gs->mobjs[i] = mobjs[i].info;
    for(i=0; i<nsectors; i++)
    {
        gs->sectorinfos[i].floorheight = sectors[i].floorheight;
        gs->sectorinfos[i].ceilheight = sectors[i].ceilheight;
        gs->sectorinfos[i].floortex = sectors[i].floortex ? sectors[i].floortex - lumps - flatstart : 0;
        gs->sectorinfos[i].special = sectors[i].special;
        gs->sectorinfos[i].light = sectors[i].light;
    }
    for(i=0; i<nsidedefs; i++)
    {
        gs->sideinfos[i].upper = sidedefs[i].upper ? sidedefs[i].upper - textures : -1;
        gs->sideinfos[i].mid = sidedefs[i].mid ? sidedefs[i].mid - textures : -1;
        gs->sideinfos[i].lower = sidedefs[i].lower ? sidedefs[i].lower - textures : -1;
    }
    memcpy(gs->leaderboard, leaderboard, sizeof(leaderboard));

    memcpy(&cl->playstates[index], &cl->player.info, sizeof(playerinfo_t));
    cl->sentseqs[index] = cl->chan.outseq;
}

static playerinfo_t dummyplay = {};
static objinfo_t emptyobj = {};

static gamestate_t *basegs[GAMESTATE_WINDOW + 1];
static playerinfo_t *baseplay[GAMESTATE_WINDOW + 1];
static int nbases;

static void findbases(client_t* cl)
{
    int seq, start, index;

    nbases = 0;

    index = cl->chan.inack % GAMESTATE_WINDOW;
    if(cl->chan.inack >= cl->firstdeltaseq && cl->sentseqs[index] == cl->chan.inack)
    {
        basegs[nbases] = &cl->gamestates[index];
        baseplay[nbases] = &cl->playstates[index];
    }
    else
    {
        basegs[nbases] = &dummystate;
        baseplay[nbases] = &dummyplay;
    }
    nbases++;

    start = MAX(cl->chan.inack + 1, cl->firstdeltaseq);
    start = MAX(start, cl->chan.outseq - GAMESTATE_WINDOW + 1);
    for(seq=start; seq<=cl->chan.outseq; seq++)
    {
        index = seq % GAMESTATE_WINDOW;
        if(cl->sentseqs[index] != seq)
            continue;

        basegs[nbases] = &cl->gamestates[index];
        baseplay[nbases] = &cl->playstates[index];
        nbases++;
    }
}

static int boardfields(const boardinfo_t* compare, const boardinfo_t* info)
{
    int fieldflags;

    fieldflags = 0;
    if(compare->edict != info->edict)
        fieldflags |= BFIELD_EDICT;
    if(compare->frags != info->frags)
        fieldflags |= BFIELD_FRAGS;
    if(strcmp(compare->name, info->name))
        fieldflags |= BFIELD_NAME;

    return fieldflags;
}

static int entfields(const objinfo_t* compare, const objinfo_t* info)
{
    bool spawned;
    int fieldflags;

    if(!info->exists && !compare->exists)
        return 0;

    spawned = info->exists && !compare->exists;

    fieldflags = 0;
    if(compare->exists != info->exists)
        fieldflags |= FIELD_EXISTS;
    if(info->exists && (spawned || compare->x != info->x))
        fieldflags |= FIELD_X;
    if(info->exists && (spawned || compare->y != info->y))
        fieldflags |= FIELD_Y;
    if(info->exists && (spawned || compare->z != info->z))
        fieldflags |= FIELD_Z;
    if(info->exists && (spawned || compare->angle != info->angle))
        fieldflags |= FIELD_ANGLE;
    if(info->exists && (spawned || compare->state != info->state))
        fieldflags |= FIELD_STATE;
    if(info->exists && (spawned || compare->type != info->type))
        fieldflags |= FIELD_TYPE;
    if(info->exists && (spawned || compare->xvel != info->xvel))
        fieldflags |= FIELD_XVEL;
    if(info->exists && (spawned || compare->yvel != info->yvel))
        fieldflags |= FIELD_YVEL;
    if(info->exists && (spawned || compare->zvel != info->zvel))
        fieldflags |= FIELD_ZVEL;
    if(info->exists && (spawned || compare->color != info->color))
        fieldflags |= FIELD_COLOR;
    if(info->exists && (spawned || compare->health != info->health))
        fieldflags |= FIELD_HEALTH;
    if(info->exists && (spawned || compare->flags != info->flags))
        fieldflags |= FIELD_FLAGS;
    if(info->exists && (spawned || compare->height != info->height))
        fieldflags |= FIELD_HEIGHT;

    return fieldflags;
}

static int sectorfields(const sectorinfo_t* compare, const sectorinfo_t* info)
{
    int fieldflags;

    fieldflags = 0;
    if(compare->floorheight != info->floorheight)
        fieldflags |= SFIELD_FLOOR;
    if(compare->ceilheight != info->ceilheight)
        fieldflags |= SFIELD_CEIL;
    if(compare->floortex != info->floortex)
        fieldflags |= SFIELD_FLOORTEX;
    if(compare->special != info->special)
        fieldflags |= SFIELD_SPECIAL;
    if(compare->light != info->light)
        fieldflags |= SFIELD_LIGHT;

    return fieldflags;
}

static int sidefields(const sideinfo_t* compare, const sideinfo_t* info)
{
    int fieldflags;

    fieldflags = 0;
    if(compare->upper != info->upper)
        fieldflags |= LFIELD_UPPER;
    if(compare->mid != info->mid)
        fieldflags |= LFIELD_MID;
    if(compare->lower != info->lower)
        fieldflags |= LFIELD_LOWER;

    return fieldflags;
}

static int playfields(const playerinfo_t* compare, const playerinfo_t* info)
{
    int fields;

    fields = 0;
    if(compare->flags != info->flags)
        fields |= PFIELD_FLAGS;
    if(compare->armor != info->armor)
        fields |= PFIELD_ARMOR;
    if(compare->weapons != info->weapons)
        fields |= PFIELD_WEAPONS;
    if(compare->ammo[AMMO_BUL] != info->ammo[AMMO_BUL])
        fields |= PFIELD_BULLETS;
    if(compare->ammo[AMMO_SHEL] != info->ammo[AMMO_SHEL])
        fields |= PFIELD_SHELLS;
    if(compare->ammo[AMMO_ROCK] != info->ammo[AMMO_ROCK])
        fields |= PFIELD_ROCKETS;
    if(compare->ammo[AMMO_CELL] != info->ammo[AMMO_CELL])
        fields |= PFIELD_CELLS;
    if(compare->frags != info->frags)
        fields |= PFIELD_FRAGS;
    if(compare->weapon.cur != info->weapon.cur)
        fields |= PFIELD_CURWPN;
    if(compare->weapon.pend != info->weapon.pend)
        fields |= PFIELD_PENDWPN;
    if(compare->weapon.state != info->weapon.state)
        fields |= PFIELD_WPNST;
    if(compare->weapon.time != info->weapon.time)
        fields |= PFIELD_WPNTIME;
    if(compare->shadowtime != info->shadowtime)
        fields |= PFIELD_SHADOWTIME;
    if(compare->berserktime != info->berserktime)
        fields |= PFIELD_BERSERKTIME;
    if(compare->radsuittime != info->radsuittime)
        fields |= PFIELD_RADSUITTIME;
    if(compare->invulntime != info->invulntime)
        fields |= PFIELD_INVULNTIME;

    return fields;
}

void allocgamestatesectors(void)
{
    int i, j, k;

    for(i=0; i<MAX_CLIENT; i++)
        dummystate.leaderboard[i].edict = leaderboard[i].edict = -1;

    free(dummystate.sectorinfos);
    dummystate.sectorinfos = calloc(nsectors, sizeof(sectorinfo_t));
    for(i=0; i<MAX_CLIENT; i++)
        for(j=0; j<GAMESTATE_WINDOW; j++)
        {
            free(clients[i].gamestates[j].sectorinfos);
            clients[i].gamestates[j].sectorinfos = calloc(nsectors, sizeof(sectorinfo_t));
            for(k=0; k<MAX_CLIENT; k++)
                clients[i].gamestates[j].leaderboard[k].edict = -1;
        }
}

void allocgamestatesides(void)
{
    int i, j, k;

    free(dummystate.sideinfos);
    dummystate.sideinfos = calloc(nsidedefs, sizeof(sideinfo_t));
    for(i=0; i<MAX_CLIENT; i++)
        for(j=0; j<GAMESTATE_WINDOW; j++)
        {
            free(clients[i].gamestates[j].sideinfos);
            clients[i].gamestates[j].sideinfos = calloc(nsidedefs, sizeof(sideinfo_t));
        }
}

static void addboarddeltas(int boardnum, client_t* cl, netbuf_t* buf)
{
    int i;
    int fieldflags;
    boardinfo_t info;

    info.edict = leaderboard[boardnum].edict;
    info.frags = leaderboard[boardnum].frags;
    memcpy(info.name, leaderboard[boardnum].name, PLAYER_MAXNAME+1);

    fieldflags = 0;
    for(i=0; i<nbases; i++)
        fieldflags |= boardfields(&basegs[i]->leaderboard[boardnum], &info);

    if(!fieldflags)
        return;

    netbuf_writeu16(buf, boardnum);
    netbuf_writeu8(buf, fieldflags);
    if(fieldflags & BFIELD_EDICT)
        netbuf_writei16(buf, info.edict);
    if(fieldflags & BFIELD_FRAGS)
        netbuf_writeu16(buf, info.frags);
    if(fieldflags & BFIELD_NAME)
        netbuf_writedata(buf, info.name, sizeof(info.name));
}

static void addentdeltas(int edict, client_t* cl, netbuf_t* buf)
{
    int i;
    int fieldflags;
    const objinfo_t *compare;
    objinfo_t *info;

    info = &mobjs[edict].info;

    fieldflags = 0;
    for(i=0; i<nbases; i++)
    {
        // slots past maxmobj weren't copied when the snapshot was saved
        compare = edict <= basegs[i]->maxmobj ? &basegs[i]->mobjs[edict] : &emptyobj;
        fieldflags |= entfields(compare, info);
    }

    // ent is the exact same
    if(!fieldflags)
        return;

    netbuf_writeu16(buf, edict);
    netbuf_writeu16(buf, fieldflags);
    if(fieldflags & FIELD_EXISTS)
        netbuf_writeu8(buf, info->exists);
    if(fieldflags & FIELD_X)
        netbuf_writefloat(buf, info->x);
    if(fieldflags & FIELD_Y)
        netbuf_writefloat(buf, info->y);
    if(fieldflags & FIELD_Z)
        netbuf_writefloat(buf, info->z);
    if(fieldflags & FIELD_ANGLE)
        netbuf_writeu32(buf, info->angle);
    if(fieldflags & FIELD_STATE)
        netbuf_writei16(buf, info->state);
    if(fieldflags & FIELD_TYPE)
        netbuf_writei16(buf, info->type);
    if(fieldflags & FIELD_XVEL)
        netbuf_writefloat(buf, info->xvel);
    if(fieldflags & FIELD_YVEL)
        netbuf_writefloat(buf, info->yvel);
    if(fieldflags & FIELD_ZVEL)
        netbuf_writefloat(buf, info->zvel);
    if(fieldflags & FIELD_COLOR)
        netbuf_writeu8(buf, info->color);
    if(fieldflags & FIELD_HEALTH)
        netbuf_writei16(buf, info->health);
    if(fieldflags & FIELD_FLAGS)
        netbuf_writei32(buf, info->flags);
    if(fieldflags & FIELD_HEIGHT)
        netbuf_writei16(buf, info->height);
}

static void addsectordeltas(int sectornum, client_t* cl, netbuf_t* buf)
{
    int i;
    int fieldflags;
    sectorinfo_t info;

    info.floorheight = sectors[sectornum].floorheight;
    info.ceilheight = sectors[sectornum].ceilheight;
    info.floortex = sectors[sectornum].floortex ? sectors[sectornum].floortex - lumps - flatstart : 0;
    info.special = sectors[sectornum].special;
    info.light = sectors[sectornum].light;

    fieldflags = 0;
    for(i=0; i<nbases; i++)
        fieldflags |= sectorfields(&basegs[i]->sectorinfos[sectornum], &info);

    if(!fieldflags)
        return;

    netbuf_writeu16(buf, sectornum);
    netbuf_writeu8(buf, fieldflags);
    if(fieldflags & SFIELD_FLOOR)
        netbuf_writefloat(buf, info.floorheight);
    if(fieldflags & SFIELD_CEIL)
        netbuf_writefloat(buf, info.ceilheight);
    if(fieldflags & SFIELD_FLOORTEX)
        netbuf_writei16(buf, info.floortex);
    if(fieldflags & SFIELD_SPECIAL)
        netbuf_writeu8(buf, info.special);
    if(fieldflags & SFIELD_LIGHT)
        netbuf_writeu8(buf, info.light);
}

static void addsidedeltas(int sidenum, client_t* cl, netbuf_t* buf)
{
    int i;
    int fieldflags;
    sideinfo_t info;

    info.upper = sidedefs[sidenum].upper ? sidedefs[sidenum].upper - textures : -1;
    info.mid = sidedefs[sidenum].mid ? sidedefs[sidenum].mid - textures : -1;
    info.lower = sidedefs[sidenum].lower ? sidedefs[sidenum].lower - textures : -1;

    fieldflags = 0;
    for(i=0; i<nbases; i++)
        fieldflags |= sidefields(&basegs[i]->sideinfos[sidenum], &info);

    if(!fieldflags)
        return;

    netbuf_writeu16(buf, sidenum);
    netbuf_writeu8(buf, fieldflags);
    if(fieldflags & LFIELD_UPPER)
        netbuf_writei16(buf, info.upper);
    if(fieldflags & LFIELD_MID)
        netbuf_writei16(buf, info.mid);
    if(fieldflags & LFIELD_LOWER)
        netbuf_writei16(buf, info.lower);
}

static void addplaydeltas(client_t* cl, netbuf_t* buf)
{
    int i;
    int fields;
    playerinfo_t *info;

    info = &cl->player.info;

    fields = 0;
    for(i=0; i<nbases; i++)
        fields |= playfields(baseplay[i], info);

    if(!fields)
        return;

    netbuf_writeu8(buf, SVC_PLAYERDELTAS);
    netbuf_writeu32(buf, fields);
    if(fields & PFIELD_FLAGS)
        netbuf_writeu8(buf, info->flags);
    if(fields & PFIELD_ARMOR)
        netbuf_writeu16(buf, info->armor);
    if(fields & PFIELD_WEAPONS)
        netbuf_writeu16(buf, info->weapons);
    if(fields & PFIELD_BULLETS)
        netbuf_writeu16(buf, info->ammo[AMMO_BUL]);
    if(fields & PFIELD_SHELLS)
        netbuf_writeu16(buf, info->ammo[AMMO_SHEL]);
    if(fields & PFIELD_ROCKETS)
        netbuf_writeu16(buf, info->ammo[AMMO_ROCK]);
    if(fields & PFIELD_CELLS)
        netbuf_writeu16(buf, info->ammo[AMMO_CELL]);
    if(fields & PFIELD_FRAGS)
        netbuf_writeu16(buf, info->frags);
    if(fields & PFIELD_CURWPN)
        netbuf_writeu8(buf, info->weapon.cur);
    if(fields & PFIELD_PENDWPN)
        netbuf_writeu8(buf, info->weapon.pend);
    if(fields & PFIELD_WPNST)
        netbuf_writei16(buf, info->weapon.state);
    if(fields & PFIELD_WPNTIME)
        netbuf_writefloat(buf, info->weapon.time);
    if(fields & PFIELD_SHADOWTIME)
        netbuf_writefloat(buf, info->shadowtime);
    if(fields & PFIELD_BERSERKTIME)
        netbuf_writefloat(buf, info->berserktime);
    if(fields & PFIELD_RADSUITTIME)
        netbuf_writefloat(buf, info->radsuittime);
    if(fields & PFIELD_INVULNTIME)
        netbuf_writefloat(buf, info->invulntime);
}

static void buildunreliable(client_t* cl, netbuf_t* buf)
{
    int i;

    if(cl->state == CLSTATE_CONNECTED)
    {
        findbases(cl);

        netbuf_writeu8(buf, SVC_PHASETICS);
        netbuf_writei32(buf, roundtics);

        addplaydeltas(cl, buf);

        netbuf_writeu8(buf, SVC_ENTDELTAS);

        for(i=0; i<=mobjmax; i++)
            addentdeltas(i, cl, buf);

        netbuf_writeu16(buf, 0xFFFF);

        for(i=0; i<nsectors; i++)
            addsectordeltas(i, cl, buf);

        netbuf_writeu16(buf, 0xFFFF);

        for(i=0; i<nsidedefs; i++)
            addsidedeltas(i, cl, buf);

        netbuf_writeu16(buf, 0xFFFF);

        for(i=0; i<MAX_CLIENT; i++)
            addboarddeltas(i, cl, buf);

        netbuf_writeu16(buf, 0xFFFF);

        if(cl->firstdeltaseq == INT32_MAX)
            cl->firstdeltaseq = cl->chan.outseq + 1;
    }
}

void disconnectclient(int i)
{
    client_t *cl = &clients[i];

    if(cl->state == CLSTATE_DC)
        return;

    if(roundphase == PHASE_PLAYING && cl->player.mobj)
    {
        cl->player.mobj->player = NULL;
        level_removemobj(cl->player.mobj);
        memset(&cl->player.mobj->info, 0, sizeof(objinfo_t));
    }
    cl->player.mobj = NULL;

    player_free(&cl->player);

    leaderboard[i].edict = -1;
    leaderboard[i].frags = 0;

    cl->state = CLSTATE_DC;
    printf("client %d (%s) disconnected\n", i, cl->player.name);
}

void sendtoclients(void)
{
    int i;

    netbuf_t unreliable;
    netbuf_t reliable;

    for(i=0; i<MAX_CLIENT; i++)
        if(clients[i].state != CLSTATE_DC)
            leaderboard[i].frags = clients[i].player.info.frags;

    for(i=0; i<MAX_CLIENT; i++)
    {
        if(clients[i].state == CLSTATE_DC)
            continue;

        if(clients[i].chan.outseq > clients[i].chan.lastseen)
            continue;
        clients[i].chan.outseq = clients[i].chan.lastseen;

        if(clients[i].player.pickupcnt != 0)
        {
            netbuf_init(&reliable);
            while(clients[i].player.pickupcnt > 0)
            {
                netbuf_writeu8(&reliable, SVC_PICKUP);
                clients[i].player.pickupcnt -= 6;
            }
            clients[i].player.pickupcnt = 0;
            netchan_queue(&clients[i].chan, &reliable);
            netbuf_free(&reliable);
        }

        netbuf_init(&unreliable);
        buildunreliable(&clients[i], &unreliable);
        if(netchan_send(&clients[i].chan, clients[i].dc, &unreliable))
            updategamestate(&clients[i]);
        netbuf_free(&unreliable);
    }
}

void player_queuesetangle(player_t* player, angle_t angle)
{
    int i;

    netbuf_t buf;

    for(i=0; i<MAX_CLIENT; i++)
        if(clients[i].state != CLSTATE_DC && &clients[i].player == player)
            break;
    if(i >= MAX_CLIENT)
        return;

    netbuf_init(&buf);
    netbuf_writeu8(&buf, SVC_SETANGLE);
    netbuf_writeu32(&buf, angle);
    netchan_queue(&clients[i].chan, &buf);
    netbuf_free(&buf);
}

void* recvcommand(client_t* cl, void* buf, void* curpos, int len)
{
    int i;
    char msg[COMMAND_MAXCOMMAND+1];

    for(i=0; i<=COMMAND_MAXCOMMAND; i++)
    {
        msg[i] = net_readu8(buf, curpos++, len);
        if(netpacketfull)
            return NULL;
        if(!msg[i])
            break;
    }
    if(i > COMMAND_MAXCOMMAND)
        return NULL;

    commandclient = cl;
    command_parse(msg, cl->permission);
    commandclient = NULL;

    return curpos;
}

void* recvrespawn(client_t* cl, void* buf, void* curpos, int len)
{
    netbuf_t netbuf;

    if(!cl->player.mobj)
        return curpos;
    if(cl->player.mobj->info.health)
        return curpos;
    if(roundphase == PHASE_INTERMISSION)
        return curpos;

    spawnplayer(cl);

    netbuf_init(&netbuf);
    netbuf_writeu8(&netbuf, SVC_SETPLAYEDICT);
    netbuf_writei32(&netbuf, (int) (cl->player.mobj - mobjs));
    netbuf_writefloat(&netbuf, cl->player.mobj->info.x);
    netbuf_writefloat(&netbuf, cl->player.mobj->info.y);
    netbuf_writeu32(&netbuf, cl->player.mobj->info.angle);
    netchan_queue(&cl->chan, &netbuf);
    netbuf_free(&netbuf);

    return curpos;
}

void* recvuse(client_t* cl, void* buf, void* curpos, int len)
{
    if(!cl->player.mobj)
        return curpos;
    player_use(&cl->player);
    if(roundphase == PHASE_INTERMISSION)
        return curpos;
    return curpos;
}

void* recvinput(client_t* cl, void* buf, void* curpos, int len)
{
    int i, n;
    int seq;
    playercmd_t cmd;

    n = net_readu8(buf, curpos++, len);
    if(netpacketfull)
        return NULL;

    for(i=0; i<n; i++)
    {
        cmd.flags = net_readu8(buf, curpos++, len);
        cmd.angle = net_readu32(buf, curpos, len);
        curpos += 4;
        cmd.switchwpn = net_readu8(buf, curpos++, len);
        cmd.frametime = net_readfloat(buf, curpos, len);
        curpos += 4;

        if(netpacketfull)
            return NULL;

        // older commands are resent in case their packet was lost
        seq = cl->chan.lastseen - (n - 1) + i;
        if(seq <= cl->lastcmdseq)
            continue;
        cl->lastcmdseq = seq;

        // empty commands the client stored while it wasn't sending input
        if(cmd.frametime <= 0)
            continue;

        if(roundphase == PHASE_INTERMISSION)
            continue;

        cl->buttons = cmd.flags;
        cl->player.lastcmd = cmd;
        player_docmd(&cl->player, &cmd);
        weapon_tickstate(&cl->player.info.weapon, cmd.frametime);
    }

    return curpos;
}

static void recvpacket(client_t* cl, void* buf, int len)
{
    uint8_t packettype;

    void *curpos;

    curpos = netchan_recv(&cl->chan, buf, len);
    if(!curpos)
        return;

    cl->lastrecv = (uint32_t)time(NULL);

    while(1)
    {
        packettype = net_readu8(buf, curpos++, len);
        if(netpacketfull)
            break;

        switch(packettype)
        {
        case CVS_HANDSHAKE:
            curpos += PLAYER_MAXNAME + 1;
            break;
        case CSV_INPUT:
            if(!(curpos = recvinput(cl, buf, curpos, len)))
                return;
            break;
        case CSV_USE:
            if(!(curpos = recvuse(cl, buf, curpos, len)))
                return;
            break;
        case CSV_RESPAWN:
            if(!(curpos = recvrespawn(cl, buf, curpos, len)))
                return;
            break;
        case CSV_COMMAND:
            if(!(curpos = recvcommand(cl, buf, curpos, len)))
                return;
            break;
        default:
            fprintf(stderr, "recvpacket: bad packet id %d from client %d (%s)\n", packettype, (int) (cl - clients), cl->player.name);
            return;
        }
    }

    if(cl->state == CLSTATE_SHAKING && cl->chan.justgotack)
    {
        cl->state = CLSTATE_CONNECTED; // handshake acknowledged
        printf("handshake complete with client %d\n", (int) (cl - clients));
    }
}

static void processhandshake(int dc, void* buf, int len)
{
    int i, j;
    int freeslot;

    void *curpos;
    int32_t seq;
    int8_t packid;
    char *username;
    netbuf_t reply;
    int edict;
    
    curpos = buf;
    seq = net_readi32(buf, curpos, len);
    curpos += 4;
    if(netpacketfull || !(seq & 0x80000000))
        return;
    
    curpos += 8; // skip ack, qport and reliable length

    packid = net_readu8(buf, curpos++, len);
    if(netpacketfull || packid != CVS_HANDSHAKE)
        return;
    
    username = curpos;
    curpos += PLAYER_MAXNAME;

    for(i=0; i<PLAYER_MAXNAME+1; i++)
        if(!username[i])
            break;
    if(i > PLAYER_MAXNAME)
        return;

    freeslot = MAX_CLIENT;
    for(i=0; i<MAX_CLIENT; i++)
    {
        if(clients[i].state == CLSTATE_DC)
        {
            if(freeslot == MAX_CLIENT)
                freeslot = i;
            continue;
        }
        if(!strcmp(clients[i].name, username))
        {
            netbuf_init(&reply);
            netbuf_writei32(&reply, 1);
            netbuf_writei32(&reply, 0);
            netbuf_writei16(&reply, 0);
            netbuf_writeu8(&reply, SVC_NAMETAKEN);
            net_send(dc, reply.data, reply.len);
            netbuf_free(&reply);
            return;
        }
    }
    if(freeslot >= MAX_CLIENT)
    {
        netbuf_init(&reply);
        netbuf_writei32(&reply, 1);
        netbuf_writei32(&reply, 0);
        netbuf_writei16(&reply, 0);
        netbuf_writeu8(&reply, SVC_SERVERFULL);
        net_send(dc, reply.data, reply.len);
        netbuf_free(&reply);
        return;
    }
    i = freeslot;

    clients[i].state = CLSTATE_SHAKING;
    clients[i].dc = dc;
    clients[i].lastrecv = (uint32_t)time(NULL);
    clients[i].firstdeltaseq = INT_MAX;
    clients[i].lastcmdseq = 0;
    clients[i].permission = 0;
    memset(clients[i].sentseqs, 0, sizeof(clients[i].sentseqs));
    strcpy(clients[i].name, username);
    
    memset(&clients[i].chan, 0, sizeof(netchan_t));
    netchan_recv(&clients[i].chan, buf, len);
    clients[i].player.info.frags = 0;

    netbuf_init(&reply);
    netbuf_writeu8(&reply, SVC_HANDSHAKE);
    netbuf_writei32(&reply, i);

    netbuf_writeu8(&reply, roundphase);

    netbuf_writei16(&reply, nwads);
    for(j=0; j<nwads; j++)
        netbuf_writedata(&reply, wadnames[j], 13);

    edict = -1;
    if(roundphase == PHASE_PLAYING)
    {
        spawnplayer(&clients[i]);
        edict = clients[i].player.mobj - mobjs;

        netbuf_writeu8(&reply, SVC_CHANGELEVEL);
        netbuf_writeu8(&reply, level_episode);
        netbuf_writeu8(&reply, level_map);

        netbuf_writeu8(&reply, SVC_SETPLAYEDICT);
        netbuf_writei32(&reply, edict);
        netbuf_writefloat(&reply, clients[i].player.mobj->info.x);
        netbuf_writefloat(&reply, clients[i].player.mobj->info.y);
        netbuf_writeu32(&reply, clients[i].player.mobj->info.angle);
    }

    for(j=0; j<command_nsharedcvar; j++)
    {
        if(!command_sharedcvars[j].value)
            continue;
        netbuf_writeu8(&reply, SVC_CVAR);
        netbuf_writei16(&reply, j);
        netbuf_writefloat(&reply, *command_sharedcvars[j].value);
    }

    netchan_queue(&clients[i].chan, &reply);
    netbuf_free(&reply);

    leaderboard[i].edict = edict;
    leaderboard[i].frags = 0;
    memset(leaderboard[i].name, 0, sizeof(leaderboard[i].name));
    strcpy(leaderboard[i].name, clients[i].name);
}

void recvfromclients(void)
{
    int i, dc, len, npending;
    uint32_t now;
    uint8_t buf[NET_MAX_PACKET_SIZE];

    while(net_recv_disconnect(&dc))
    {
        for(i=0; i<MAX_CLIENT; i++)
            if(clients[i].state != CLSTATE_DC && clients[i].dc == dc)
                disconnectclient(i);
    }

    now = (uint32_t)time(NULL);
    for(i=0; i<MAX_CLIENT; i++)
    {
        if(clients[i].state == CLSTATE_DC)
            continue;

        clients[i].buttons = 0;
        if(now - clients[i].lastrecv > CLIENT_TIMEOUT)
        {
            printf("client %d timed out\n", i);
            disconnectclient(i);
        }
    }

    // only what's already queued, or clients sending faster than we process would stall the tic forever
    npending = net_recv_pending();
    while(npending-- > 0 && (len = net_recv(buf, sizeof(buf), &dc)) > 0)
    {
        for(i=0; i<MAX_CLIENT; i++)
            if(clients[i].state != CLSTATE_DC && clients[i].dc == dc)
                break;

        if(i >= MAX_CLIENT)
        {
            processhandshake(dc, buf, len);
            continue;
        }

        recvpacket(&clients[i], buf, len);
    }
}

static float startx, starty, startz;
static bool isoccupied;

static void checkoccupied(object_t* object)
{
    if(~object->info.flags & MF_SOLID)
        return;

    isoccupied = true;
}

static startloc_t* findstart(void)
{
    int attempts;
    startloc_t *start;

    attempts = 16;
    while(attempts--)
    {
        start = &dmstarts[prand() % numdmstarts];
        startx = start->x;
        starty = start->y;
        startz = level_getpointssector(start->x, start->y)->sector->floorheight;
        isoccupied = false;
        level_thingcollisions(startx, starty, mobjinfo[MT_PLAYER].radius, NULL, checkoccupied);
        
        if(!isoccupied)
            return start;
    }

    level_telefrag(startx, starty, mobjinfo[MT_PLAYER].radius, NULL);

    return start;
}

void spawnplayer(client_t* client)
{
    int edict;
    int frags;

    startloc_t *start;

    edict = level_findnewedict();
    assert(edict != -1);

    start = findstart();

    if(client->player.thinker)
        freethinker(client->player.thinker);

    if(client->player.mobj)
        client->player.mobj->player = NULL;

    frags = client->player.info.frags;
    memset(&client->player, 0, sizeof(player_t));
    player_initinfo(&client->player.info);
    client->player.info.frags = frags;
    player_addthinker(&client->player);
    client->player.mobj = &mobjs[edict];
    memset(client->player.mobj, 0, sizeof(object_t));
    memcpy(client->player.name, client->name, PLAYER_MAXNAME+1);
    client->player.mobj->player = &client->player;
    client->player.mobj->info.exists = true;
    client->player.mobj->info.type = MT_PLAYER;
    client->player.mobj->info.x = start->x;
    client->player.mobj->info.y = start->y;
    client->player.mobj->info.angle = start->angle;
    client->player.mobj->info.health = mobjinfo[MT_PLAYER].spawnhealth;
    client->player.mobj->info.flags = mobjinfo[MT_PLAYER].flags;
    client->player.mobj->info.height = mobjinfo[MT_PLAYER].height;
    level_placemobj(client->player.mobj);
    client->player.mobj->info.z = client->player.mobj->ssector->sector->floorheight;
    client->player.mobj->info.state = mobjinfo[MT_PLAYER].spawnstate;
    client->player.mobj->info.color = (int) (client - clients) + 1;
    weapon_initstate(&client->player.info.weapon);

    client->player.dumb = false;

    leaderboard[client - clients].edict = edict;

    level_addmobjthinker(client->player.mobj);
}

void client_authcmd(int argc, char** argv)
{
    if(!commandclient)
    {
        command_retcode = CMD_FAILED;
        command_printf("you must be a client to use this command\n");
        return;
    }

    if(argc != 2)
    {
        command_retcode = CMD_SYNTAX;
        command_printf("expected 2 arguments\n");
        return;
    }

    if(strcasecmp(argv[1], authpass))
    {
        command_retcode = CMD_FAILED;
        command_printf("incorrect password\n");
        return;
    }

    if(commandclient->permission > 0)
    {
        command_retcode = CMD_FAILED;
        command_printf("already authorized\n");
        return;
    }

    commandclient->permission = 1;
    command_printf("permission updated\n");
}

void client_clientscmd(int argc, char** argv)
{
    int i;

    char addr[64];

    for(i=0; i<MAX_CLIENT; i++)
    {
        if(clients[i].state != CLSTATE_CONNECTED)
            continue;;

        if(!net_getaddress(clients[i].dc, addr, sizeof(addr)))
            strcpy(addr, "---");
        
        command_printf("client %d - name: \"%s\", permission: %d, ip: %s\n", i, clients[i].name, clients[i].permission, addr);
    }
}
