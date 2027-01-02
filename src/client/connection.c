#include "connection.h"

#include <emscripten.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

#define HANDSHAKE_TIMEOUT_MS 5000.0

#include "client.h"
#include "clsnd.h"
#include "command.h"
#include "level.h"
#include "mainmenu.h"
#include "menu.h"
#include "mus.h"
#include "net.h"
#include "netchan.h"
#include "options.h"
#include "packets.h"
#include "predict.h"
#include "render.h"
#include "round.h"
#include "snd.h"
#include "stbar.h"
#include "wad.h"

conn_t serverconn = {};
float lastrecvtime = -1.0;
char connection_log[CONNECTION_LOG_LEN] = {};
bool connectionfailed = false;

static void failconnection(const char* reason)
{
    strncpy(connection_log, reason, CONNECTION_LOG_LEN - 1);
    connectionfailed = true;
    mainmenu_failconn();
    serverconn.state = CLSTATE_DC;

    EM_ASM({disconnectFromGame();});
    net_reset();
}

// called from js, reasons match CONNFAIL_* in pre.js
EMSCRIPTEN_KEEPALIVE
void net_connfailed(int reason)
{
    if(serverconn.state == CLSTATE_CONNECTED || connectionfailed)
        return;

    switch(reason)
    {
    case 0:
        failconnection("could not reach signaling server.");
        break;
    case 1:
        failconnection("could not connect to server.");
        break;
    default:
        failconnection("connection timed out.");
        break;
    }
}

void beginconnection(void)
{
    strcpy(connection_log, "connecting...");
    connectionfailed = false;
    serverconn.state = CLSTATE_DC;
    net_reset();
}

void leaveserver(void)
{
    EM_ASM({disconnectFromGame();});
    net_reset();
    serverconn.state = CLSTATE_DC;
    serverconn.edict = -1;

    player_free(&player);
    player.mobj = NULL;
    level_unload();

    free(oldgs.sectorinfos);
    free(newgs.sectorinfos);
    free(oldgs.sideinfos);
    free(newgs.sideinfos);
    oldgs.sectorinfos = newgs.sectorinfos = NULL;
    oldgs.sideinfos = newgs.sideinfos = NULL;

    screen_wipe();
    screen_setpal(palettes[0]);
    mus_startlmp(wad_findlump("D_INTRO", true));

    curgs = CLGS_MAINMENU;
    curmenu = NULL;
}

static void connect(void)
{
    netbuf_t buf;
    char username[PLAYER_MAXNAME+1];

    strcpy(connection_log, "sending handshake...");

    memset(&serverconn.chan, 0, sizeof(netchan_t));
    strncpy(username, player.name, PLAYER_MAXNAME);

    netbuf_init(&buf);
    netbuf_writeu8(&buf, CVS_HANDSHAKE);
    netbuf_writedata(&buf, username, PLAYER_MAXNAME+1);
    netchan_queue(&serverconn.chan, &buf);
    netbuf_free(&buf);
}

static void* recvmsg(void* buf, void* curpos, int len)
{
    channel_e channel;
    int cpos;
    char c;
    char data[MAX_CLMSG+1];

    channel = net_readu8(buf, curpos, len);
    curpos += 1;
    if(netpacketfull)
        return NULL;

    switch(channel)
    {
    case CHANNEL_STD:
        cpos = 0;
        while(1)
        {
            c = net_readu8(buf, curpos, len);
            curpos += 1;
            if(netpacketfull)
                return NULL;
            data[cpos++] = c;
            if(!c || cpos >= MAX_CLMSG)
                break;
        }
        data[MAX_CLMSG] = 0;

        printf("%s", data);
        break;
    case CHANNEL_CHAT:
        break;
    default:
        return NULL;
    }

    return curpos;
}

static void* recvsetplayedict(void* buf, void* curpos, int len)
{
    int i;
    int edict;
    int frags;
    float spawnx, spawny;
    angle_t spawnangle;

    edict = net_readi32(buf, curpos, len);
    curpos += 4;
    spawnx = net_readfloat(buf, curpos, len);
    curpos += 4;
    spawny = net_readfloat(buf, curpos, len);
    curpos += 4;
    spawnangle = net_readu32(buf, curpos, len);
    curpos += 4;
    if(netpacketfull)
        return NULL;

    if(!INRANGE(edict, 0, MAX_MOBJ-1))
        return curpos;

    if(player.mobj)
        player.mobj->player = NULL;
    
    serverconn.edict = edict;
    player.mobj = &mobjs[edict];
    level_unplacemobj(player.mobj);
    frags = player.info.frags;
    player_initinfo(&player.info);
    player.info.frags = frags;

    memset(player.mobj, 0, sizeof(object_t));
    player.mobj->player = &player;
    player.dumb = true;
    player.mobj->info.exists = true;
    player.mobj->info.type = MT_PLAYER;
    player.mobj->info.x = spawnx;
    player.mobj->info.y = spawny;
    player.mobj->info.angle = spawnangle;
    player.mobj->info.health = mobjinfo[MT_PLAYER].spawnhealth;
    player.mobj->info.flags = mobjinfo[MT_PLAYER].flags;
    player.mobj->info.height = mobjinfo[MT_PLAYER].height;
    level_placemobj(player.mobj);
    player.mobj->info.z = player.mobj->ssector->sector->floorheight;
    player.mobj->info.state = mobjinfo[MT_PLAYER].spawnstate;

    newgs.mobjs[edict] = player.mobj->info;
    if(newgs.maxmobj < edict)
        newgs.maxmobj = edict;

    if(player.thinker)
        freethinker(player.thinker);
    player_addthinker(&player);

    weapon_initstate(&startwpn);
    player.info.weapon = startwpn;

    for(i = serverconn.chan.inack + 1; i <= serverconn.chan.outseq; i++)
        memset(&inputwindow[i % PRED_WINDOW], 0, sizeof(playercmd_t));
    resetviewheight();
    
    screen_wipe();

    stbar_justreset = true;

    return curpos;
}

static void* recvboarddeltas(void* buf, void* curpos, int len)
{
    int boardnum;
    int fields;
    boardinfo_t *info;

    if(!curpos)
        return NULL;

    while(1)
    {
        boardnum = net_readu16(buf, curpos, len);
        curpos += 2;
        if(boardnum == 0xFFFF || netpacketfull)
            break;

        fields = net_readu8(buf, curpos, len);
        curpos += 1;
        if(netpacketfull)
            break;

        info = &newgs.leaderboard[boardnum];
        if(fields & BFIELD_EDICT)
        {
            info->edict = net_readi16(buf, curpos, len);
            curpos += 2;
        }
        if(fields & BFIELD_FRAGS)
        {
            info->frags = net_readu16(buf, curpos, len);
            curpos += 2;
        }
        if(fields & BFIELD_NAME)
        {
            net_readdata(info->name, PLAYER_MAXNAME+1, buf, curpos, len);
            curpos += PLAYER_MAXNAME+1;
        }
    }

    if(netpacketfull)
        return NULL;

    memcpy(leaderboard, newgs.leaderboard, sizeof(leaderboard));

    return curpos;
}

static void* recvsectordeltas(void* buf, void* curpos, int len)
{
    int sectornum;
    int fields;
    sectorinfo_t *info;

    while(1)
    {
        sectornum = net_readu16(buf, curpos, len);
        curpos += 2;
        if(sectornum == 0xFFFF || netpacketfull)
            break;

        fields = net_readu8(buf, curpos, len);
        curpos += 1;
        if(netpacketfull)
            break;

        info = newgs.sectorinfos ? &newgs.sectorinfos[sectornum] : NULL;
        if(fields & SFIELD_FLOOR)
        {
            float v = net_readfloat(buf, curpos, len);
            curpos += 4;
            if(info) info->floorheight = v;
        }
        if(fields & SFIELD_CEIL)
        {
            float v = net_readfloat(buf, curpos, len);
            curpos += 4;
            if(info) info->ceilheight = v;
        }
        if(fields & SFIELD_FLOORTEX)
        {
            int16_t t = net_readi16(buf, curpos, len);
            curpos += 2;
            if(info) info->floortex = t;
        }
        if(fields & SFIELD_SPECIAL)
        {
            uint8_t t = net_readu8(buf, curpos, len);
            curpos += 1;
            if(info) info->special = t;
        }
        if(fields & SFIELD_LIGHT)
        {
            uint8_t t = net_readu8(buf, curpos, len);
            curpos += 1;
            if(info)
            {
                info->light = t;
                sectors[sectornum].light = t;
            }
        }
    }

    if(netpacketfull)
        return NULL;

    return curpos;
}

static texture_t* sidetex(int16_t tex)
{
    if(tex < 0 || tex >= ntextures)
        return NULL;

    return &textures[tex];
}

static void* recvsidedeltas(void* buf, void* curpos, int len)
{
    int sidenum;
    int fields;
    sideinfo_t *info;
    int16_t tex;

    if(!curpos)
        return NULL;

    while(1)
    {
        sidenum = net_readu16(buf, curpos, len);
        curpos += 2;
        if(sidenum == 0xFFFF || netpacketfull)
            break;

        fields = net_readu8(buf, curpos, len);
        curpos += 1;
        if(netpacketfull)
            break;

        info = newgs.sideinfos && sidenum < nsidedefs ? &newgs.sideinfos[sidenum] : NULL;
        if(fields & LFIELD_UPPER)
        {
            tex = net_readi16(buf, curpos, len);
            curpos += 2;
            if(info)
            {
                info->upper = tex;
                sidedefs[sidenum].upper = sidetex(tex);
            }
        }
        if(fields & LFIELD_MID)
        {
            tex = net_readi16(buf, curpos, len);
            curpos += 2;
            if(info)
            {
                info->mid = tex;
                sidedefs[sidenum].mid = sidetex(tex);
            }
        }
        if(fields & LFIELD_LOWER)
        {
            tex = net_readi16(buf, curpos, len);
            curpos += 2;
            if(info)
            {
                info->lower = tex;
                sidedefs[sidenum].lower = sidetex(tex);
            }
        }
    }

    if(netpacketfull)
        return NULL;

    return curpos;
}

static void* recvsound(void* buf, void* curpos, int len)
{
    uint8_t sfxid, flags;
    int edict;
    float x, y;

    sfxid = net_readu8(buf, curpos++, len);
    flags = net_readu8(buf, curpos++, len);
    if(netpacketfull)
        return NULL;
    if(flags & SND_HASEDICT)
    {
        edict = net_readu16(buf, curpos, len);
        curpos += 2;
        if(netpacketfull)
            return NULL;
        if(edict == serverconn.edict && (sfxid == sfx_pistol || sfxid == sfx_shotgn || sfxid == sfx_bfg || sfxid == sfx_sawhit || sfxid == sfx_sawful))
            return curpos;

        snd_playsoundedict(sfxid, edict);
    }
    else if(flags & SND_HASPOS)
    {
        x = net_readfloat(buf, curpos, len); curpos += 4;
        y = net_readfloat(buf, curpos, len); curpos += 4;
        if(netpacketfull)
            return NULL;
        snd_playsoundpos(sfxid, x, y);
    }

    return curpos;
}

static void* recvplayerdeltas(void* buf, void* curpos, int len)
{
    int fields;
    playerinfo_t info;

    fields = net_readu32(buf, curpos, len);
    curpos += 4;
    if(netpacketfull)
        return NULL;

    info = player.info;
    if(fields & PFIELD_FLAGS)
    {
        info.flags = net_readu8(buf, curpos, len);
        curpos += 1;
    }
    if(fields & PFIELD_ARMOR)
    {
        info.armor = net_readu16(buf, curpos, len);
        curpos += 2;
    }
    if(fields & PFIELD_WEAPONS)
    {
        info.weapons = net_readu16(buf, curpos, len);
        curpos += 2;
    }
    if(fields & PFIELD_BULLETS)
    {
        info.ammo[AMMO_BUL] = net_readu16(buf, curpos, len);
        curpos += 2;
    }
    if(fields & PFIELD_SHELLS)
    {
        info.ammo[AMMO_SHEL] = net_readu16(buf, curpos, len);
        curpos += 2;
    }
    if(fields & PFIELD_ROCKETS)
    {
        info.ammo[AMMO_ROCK] = net_readu16(buf, curpos, len);
        curpos += 2;
    }
    if(fields & PFIELD_CELLS)
    {
        info.ammo[AMMO_CELL] = net_readu16(buf, curpos, len);
        curpos += 2;
    }
    if(fields & PFIELD_FRAGS)
    {
        info.frags = net_readu16(buf, curpos, len);
        curpos += 2;
    }
    if(fields & PFIELD_CURWPN)
    {
        startwpn.cur = net_readu8(buf, curpos, len);
        curpos += 1;
    }
    if(fields & PFIELD_PENDWPN)
    {
        startwpn.pend = net_readu8(buf, curpos, len);
        curpos += 1;
    }
    if(fields & PFIELD_WPNST)
    {
        startwpn.state = net_readi16(buf, curpos, len);
        curpos += 2;
    }
    if(fields & PFIELD_WPNTIME)
    {
        startwpn.time = net_readfloat(buf, curpos, len);
        curpos += 4;
    }
    if(fields & PFIELD_SHADOWTIME)
    {
        info.shadowtime = net_readfloat(buf, curpos, len);
        curpos += 4;
    }
    if(fields & PFIELD_BERSERKTIME)
    {
        info.berserktime = net_readfloat(buf, curpos, len);
        curpos += 4;
    }
    if(fields & PFIELD_RADSUITTIME)
    {
        info.radsuittime = net_readfloat(buf, curpos, len);
        curpos += 4;
    }
    if(fields & PFIELD_INVULNTIME)
    {
        info.invulntime = net_readfloat(buf, curpos, len);
        curpos += 4;
    }

    if(netpacketfull)
        return NULL;

    player.info = info;

    return curpos;
}

static void* recventdeltas(void* buf, void* curpos, int len)
{
    int edict;
    int fields;
    objinfo_t *info;

    while(1)
    {
        edict = net_readu16(buf, curpos, len);
        curpos += 2;
        if(edict == 0xFFFF || netpacketfull)
            break;

        fields = net_readu16(buf, curpos, len);
        curpos += 2;
        if(netpacketfull)
            break;

        if(edict > newgs.maxmobj)
            newgs.maxmobj = edict;

        info = &newgs.mobjs[edict];
        if(fields & FIELD_EXISTS)
        {
            info->exists = net_readu8(buf, curpos, len);
            curpos += 1;
        }
        if(fields & FIELD_X)
        {
            info->x = net_readfloat(buf, curpos, len);
            curpos += 4;
        }
        if(fields & FIELD_Y)
        {
            info->y = net_readfloat(buf, curpos, len);
            curpos += 4;
        }
        if(fields & FIELD_Z)
        {
            info->z = net_readfloat(buf, curpos, len);
            curpos += 4;
        }
        if(fields & FIELD_ANGLE)
        {
            info->angle = net_readu32(buf, curpos, len);
            curpos += 4;
        }
        if(fields & FIELD_STATE)
        {
            info->state = net_readi16(buf, curpos, len);
            curpos += 2;
        }
        if(fields & FIELD_TYPE)
        {
            info->type = net_readi16(buf, curpos, len);
            curpos += 2;
        }
        if(fields & FIELD_XVEL)
        {
            info->xvel = net_readfloat(buf, curpos, len);
            curpos += 4;
        }
        if(fields & FIELD_YVEL)
        {
            info->yvel = net_readfloat(buf, curpos, len);
            curpos += 4;
        }
        if(fields & FIELD_ZVEL)
        {
            info->zvel = net_readfloat(buf, curpos, len);
            curpos += 4;
        }
        if(fields & FIELD_COLOR)
        {
            info->color = net_readu8(buf, curpos, len);
            curpos += 1;
        }
        if(fields & FIELD_HEALTH)
        {
            info->health = net_readi16(buf, curpos, len);
            curpos += 2;
        }
        if(fields & FIELD_FLAGS)
        {
            info->flags = net_readi32(buf, curpos, len);
            curpos += 4;
        }
        if(fields & FIELD_HEIGHT)
        {
            info->height = net_readi16(buf, curpos, len);
            curpos += 2;
        }

        if(!info->exists)
            memset(info, 0, sizeof(*info));
    }

    if(netpacketfull)
        return NULL;

    curpos = recvsectordeltas(buf, curpos, len);
    curpos = recvsidedeltas(buf, curpos, len);
    return recvboarddeltas(buf, curpos, len);
}

static void* recvclev(void* buf, void* curpos, int len)
{
    int i;
    int8_t e, m;

    if(serverconn.state != CLSTATE_CONNECTED)
        return curpos + 2;

    e = net_readi8(buf, curpos++, len);
    m = net_readi8(buf, curpos++, len);
    if(netpacketfull)
        return NULL;

    level_load(e, m);
    mus_start(e, m);
    roundphase = PHASE_PLAYING;
    screen_wipe();

    free(oldgs.sectorinfos);
    free(newgs.sectorinfos);
    free(oldgs.sideinfos);
    free(newgs.sideinfos);
    oldgs.sectorinfos = malloc(nsectors * sizeof(sectorinfo_t));
    newgs.sectorinfos = malloc(nsectors * sizeof(sectorinfo_t));
    oldgs.sideinfos = malloc(nsidedefs * sizeof(sideinfo_t));
    newgs.sideinfos = malloc(nsidedefs * sizeof(sideinfo_t));
    for(i=0; i<nsectors; i++)
    {
        oldgs.sectorinfos[i].floorheight = sectors[i].floorheight;
        oldgs.sectorinfos[i].ceilheight = sectors[i].ceilheight;
        oldgs.sectorinfos[i].floortex = sectors[i].floortex ? sectors[i].floortex - lumps - flatstart : 0;
        oldgs.sectorinfos[i].special = sectors[i].special;
        oldgs.sectorinfos[i].light = sectors[i].light;
        newgs.sectorinfos[i].floorheight = sectors[i].floorheight;
        newgs.sectorinfos[i].ceilheight = sectors[i].ceilheight;
        newgs.sectorinfos[i].floortex = sectors[i].floortex ? sectors[i].floortex - lumps - flatstart : 0;
        newgs.sectorinfos[i].special = sectors[i].special;
        newgs.sectorinfos[i].light = sectors[i].light;
    }
    for(i=0; i<nsidedefs; i++)
    {
        oldgs.sideinfos[i].upper = newgs.sideinfos[i].upper = sidedefs[i].upper ? sidedefs[i].upper - textures : -1;
        oldgs.sideinfos[i].mid = newgs.sideinfos[i].mid = sidedefs[i].mid ? sidedefs[i].mid - textures : -1;
        oldgs.sideinfos[i].lower = newgs.sideinfos[i].lower = sidedefs[i].lower ? sidedefs[i].lower - textures : -1;
    }

    memset(oldgs.mobjs, 0, sizeof(oldgs.mobjs));
    memset(newgs.mobjs, 0, sizeof(newgs.mobjs));
    for(i=0; i<=mobjmax; i++)
        oldgs.mobjs[i] = newgs.mobjs[i] = mobjs[i].info;
    oldgs.maxmobj = newgs.maxmobj = mobjmax;

    player.info.frags = 0;
    for(i=0; i<MAX_CLIENT; i++)
        leaderboard[i].frags = newgs.leaderboard[i].frags = 0;

    stbar_justreset = true;

    return curpos;
}

static void* recvshake(void* buf, void* curpos, int len)
{
    int i;

    int nwads;
    char wadname[13];
    char name[PLAYER_MAXNAME+1];

    strcpy(connection_log, "handshake recieved...");

    serverconn.clientid = net_readi32(buf, curpos, len);
    curpos += 4;
    if(netpacketfull)
        return NULL;

    serverconn.edict = -1;

    roundphase = net_readu8(buf, curpos, len);
    curpos++;
    if(netpacketfull)
        return NULL;

    nwads = net_readi16(buf, curpos, len);
    curpos += 2;
    if(netpacketfull)
        return NULL;

    for(i=0; i<nwads; i++)
    {
        net_readdata(wadname, 13, buf, curpos, len);
        curpos += 13;
        if(netpacketfull)
            return NULL;

        wadname[12] = 0;
        if(strcmp(wadname, "doom.wad"))
        {
            wad_load(wadname);
            snd_findlumps();
            options_findlumps();
        }
    }

    render_init();
    stbar_init();
    mus_init();

    strcpy(name, player.name);
    memset(&player, 0, sizeof(player));
    strcpy(player.name, name);
    player.dumb = true;

    player.mobj = NULL;

    memset(leaderboard, 0, sizeof(leaderboard));
    memset(newgs.leaderboard, 0, sizeof(newgs.leaderboard));
    for(i=0; i<MAX_CLIENT; i++)
        leaderboard[i].edict = newgs.leaderboard[i].edict = -1;

    serverconn.state = CLSTATE_CONNECTED;
    curgs = CLGS_CONNECTED;
    curmenu = NULL;

    return curpos;
}

static void* recvsetangle(void* buf, void* curpos, int len)
{
    angle_t angle;

    angle = net_readu32(buf, curpos, len);
    curpos += 4;
    if(netpacketfull)
        return NULL;

    if(player.mobj)
        player.mobj->info.angle = angle;

    return curpos;
}

static void recvpacket(void *buf, int len)
{
    void *curpos;
    uint8_t packid;
    int id;
    float val;

    curpos = netchan_recv(&serverconn.chan, buf, len);
    if(!curpos)
        return;

    while(1)
    {
        packid = net_readu8(buf, curpos++, len);
        if(netpacketfull)
            break;

        switch(packid)
        {
        case SVC_HANDSHAKE:
            if(!(curpos = recvshake(buf, curpos, len)))
                return;
            break;
        case SVC_SERVERFULL:
            failconnection("server is full.");
            return;
        case SVC_CHANGELEVEL:
            if(!(curpos = recvclev(buf, curpos, len)))
                return;
            break;
        case SVC_ENTDELTAS:
            if(!(curpos = recventdeltas(buf, curpos, len)))
                return;
            break;
        case SVC_PLAYERDELTAS:
            if(!(curpos = recvplayerdeltas(buf, curpos, len)))
                return;
            break;
        case SVC_SOUND:
            if(!(curpos = recvsound(buf, curpos, len)))
                return;
            break;
        case SVC_SETPLAYEDICT:
            if(!(curpos = recvsetplayedict(buf, curpos, len)))
                return;
            break;
        case SVC_PICKUP:
            player.pickupcnt += 6;
            break;
        case SVC_NAMETAKEN:
            failconnection("name is taken.");
            return;
        case SVC_FINISHROUND:
            mus_startlmp(wad_findlump("D_INTER", true));
            level_unload();
            roundphase = PHASE_INTERMISSION;
            screen_wipe();
            stbar_justreset = true;
            break;
        case SVC_PHASETICS:
            roundtics = net_readi32(buf, curpos, len);
            curpos += 4;
            break;
        case SVC_SETANGLE:
            if(!(curpos = recvsetangle(buf, curpos, len)))
                return;
            break;
        case SVC_DAMAGEDIR:
            stbar_damagedir = net_readi8(buf, curpos, len);
            stbar_gotdamage = true;
            curpos++;
            break;
        case SVC_MESSAGE:
            if(!(curpos = recvmsg(buf, curpos, len)))
                return;
            break;
        case SVC_CVAR:
            id = net_readi16(buf, curpos, len);
            curpos += 2;
            val = net_readfloat(buf, curpos, len);
            curpos += 4;
            if(netpacketfull || id < 0 || id >= command_nsharedcvar || !command_sharedcvars[id].value)
                return;
            *command_sharedcvars[id].value = val;
            break;
        default:
            fprintf(stderr, "bad packet id %d from server\n", packid);
            return;
        }

        if(netpacketfull)
            break;
    }
}

void recvfromserver(float curtime)
{
    uint8_t buf[NET_MAX_PACKET_SIZE];
    int len;
    bool received;
    sectorinfo_t *oldsectors;
    sideinfo_t *oldsides;

    received = false;
    while((len = net_recv(buf, sizeof(buf), NULL)) > 0)
    {
        if(!received)
        {
            oldsectors = oldgs.sectorinfos;
            oldsides = oldgs.sideinfos;
            memcpy(&oldgs, &newgs, sizeof(gamestate_t));
            oldgs.sectorinfos = oldsectors;
            oldgs.sideinfos = oldsides;
            if(oldsectors && newgs.sectorinfos)
                memcpy(oldsectors, newgs.sectorinfos, nsectors * sizeof(sectorinfo_t));
            if(oldsides && newgs.sideinfos)
                memcpy(oldsides, newgs.sideinfos, nsidedefs * sizeof(sideinfo_t));
            received = true;
        }
        lastrecvtime = curtime;
        recvpacket(buf, len);
    }
}

static void writecmd(netbuf_t* buf, const playercmd_t* cmd)
{
    netbuf_writeu8(buf, cmd->flags);
    netbuf_writeu32(buf, cmd->angle);
    netbuf_writeu8(buf, cmd->switchwpn);
    netbuf_writefloat(buf, cmd->frametime);
}

void buildunreliable(netbuf_t* buf)
{
    int i, n;
    int seq;

    if(!sendinputs)
        return;

    seq = serverconn.chan.outseq + 1;
    
    n = MIN(CMD_BACKUP, seq);

    netbuf_writeu8(buf, CSV_INPUT);
    netbuf_writeu8(buf, n);
    for(i=n-1; i>0; i--)
        writecmd(buf, &inputwindow[(seq - i) % PRED_WINDOW]);
    writecmd(buf, &inputcmd);
}

void sendtoserver(void)
{
    double now;
    netbuf_t buf;

    if(connectionfailed || !net_connected())
    {
        serverconn.state = CLSTATE_DC;
        return;
    }

    now = emscripten_get_now();

    if(serverconn.state == CLSTATE_DC)
    {
        connect();
        serverconn.shaketimer = now;
        serverconn.state = CLSTATE_SHAKING;
    }

    if(serverconn.state == CLSTATE_SHAKING &&
       now - serverconn.shaketimer > HANDSHAKE_TIMEOUT_MS)
    {
        failconnection("handshake timed out.");
        return;
    }

    if(serverconn.state != CLSTATE_DC)
    {
        netbuf_init(&buf);
        buildunreliable(&buf);
        netchan_send(&serverconn.chan, net_server_dc(), &buf);
        netbuf_free(&buf);

        if(sendinputs)
            inputwindow[serverconn.chan.outseq % PRED_WINDOW] = inputcmd;
        else
            memset(&inputwindow[serverconn.chan.outseq % PRED_WINDOW], 0, sizeof(playercmd_t));
    }
}

EMSCRIPTEN_KEEPALIVE
void net_keepalive(void)
{
    recvfromserver(emscripten_get_now() / 1000.0);
    sendinputs = false;
    sendtoserver();
}
