#include "predict.h"

#include <string.h>

#include "connection.h"
#include "visweapon.h"

playercmd_t inputwindow[PRED_WINDOW] = {};
gamestate_t oldgs = {};
gamestate_t newgs = {};
wpnst_t startwpn = {};

typedef struct
{
    float height;
    float delta;
} viewst_t;

static viewst_t viewstates[PRED_WINDOW] = {};

void saveviewheight(int seq)
{
    viewstates[seq % PRED_WINDOW].height = pviewheight;
    viewstates[seq % PRED_WINDOW].delta = deltaviewheight;
}

void resetviewheight(void)
{
    int i;

    pviewheight = VIEWHEIGHT;
    deltaviewheight = 0;
    for(i=0; i<PRED_WINDOW; i++)
        saveviewheight(i);
}

// mobjfloorheight as the server had it in the newest snapshot
static void serverheights(object_t* mobj)
{
    int i;

    if(newgs.sectorinfos)
    {
        for(i=0; i<nsectors; i++)
        {
            sectors[i].floorheight = newgs.sectorinfos[i].floorheight;
            sectors[i].ceilheight = newgs.sectorinfos[i].ceilheight;
        }
    }

    level_mobjheights(mobj);
}

void predictplayer(float abstime)
{
    int i;
    int start, end;
    bool onfloor;
    wpnst_t savewpn;

    player.info.weapon = startwpn;

    level_unplacemobj(&mobjs[serverconn.edict]);
    mobjs[serverconn.edict].info = newgs.mobjs[serverconn.edict];
    level_placemobj(&mobjs[serverconn.edict]);
    
    serverheights(&mobjs[serverconn.edict]);
    onfloor = mobjs[serverconn.edict].info.z <= mobjfloorheight;
    interpsectors(abstime);
    level_mobjheights(&mobjs[serverconn.edict]);
    if(onfloor || mobjs[serverconn.edict].info.z < mobjfloorheight)
        mobjs[serverconn.edict].info.z = mobjfloorheight;

    pviewheight = viewstates[serverconn.chan.inack % PRED_WINDOW].height;
    deltaviewheight = viewstates[serverconn.chan.inack % PRED_WINDOW].delta;

    start = serverconn.chan.inack + 1;
    end = serverconn.chan.outseq;

    if(end - start >= PRED_WINDOW)
        return;

    curwpnplayer = &player;

    weaponprediction = true;
    for(i=start; i<=end; i++)
    {
        if(inputwindow[i % PRED_WINDOW].frametime <= 0)
        {
            saveviewheight(i);
            continue;
        }

        player.lastcmd = inputwindow[i % PRED_WINDOW];
        player_docmd(&player, &inputwindow[i % PRED_WINDOW]);
        weapon_tickstate(&player.info.weapon, inputwindow[i % PRED_WINDOW].frametime);
        player_tickviewheight(player.mobj, inputwindow[i % PRED_WINDOW].frametime);
        saveviewheight(i);
    }
}

void snapentities(void)
{
    int i;

    for(i=0; i<=newgs.maxmobj; i++)
    {
        if(i == serverconn.edict)
            continue;

        level_unplacemobj(&mobjs[i]);
        if(!newgs.mobjs[i].exists)
        {
            memset(&mobjs[i].info, 0, sizeof(objinfo_t));
            continue;
        }

        mobjs[i].info = newgs.mobjs[i];
        level_placemobj(&mobjs[i]);
    }
}

void interpent(float t, int edict)
{
    objinfo_t *obj, *old, *new;

    obj = &mobjs[edict].info;
    old = &oldgs.mobjs[edict];
    new = &newgs.mobjs[edict];

    *obj = *new;
    obj->x = LERP(old->x, new->x, t);
    obj->y = LERP(old->y, new->y, t);
    obj->z = LERP(old->z, new->z, t);

    level_unplacemobj(&mobjs[edict]);
    level_placemobj(&mobjs[edict]);
}

void interpsectors(float abstime)
{
    int i;
    float t;

    if(!oldgs.sectorinfos || !newgs.sectorinfos)
        return;

    t = (abstime - lastrecvtime) * TICRATE;
    t = CLAMP(t, 0, 1);

    for(i=0; i<nsectors; i++)
    {
        sectors[i].floorheight = LERP(oldgs.sectorinfos[i].floorheight, newgs.sectorinfos[i].floorheight, t);
        sectors[i].ceilheight = LERP(oldgs.sectorinfos[i].ceilheight, newgs.sectorinfos[i].ceilheight, t);
        sectors[i].floortex = newgs.sectorinfos[i].floortex ? newgs.sectorinfos[i].floortex + lumps + flatstart : NULL;
        sectors[i].special = newgs.sectorinfos[i].special;
    }
}

void interpentities(float abstime)
{
    int i;

    float interptime;

    interptime = (abstime - lastrecvtime) * TICRATE;
    interptime = CLAMP(interptime, 0, 1);

    for(i=0; i<=newgs.maxmobj; i++)
    {
        if(i == serverconn.edict)
            continue;

        if(!newgs.mobjs[i].exists)
        {
            level_unplacemobj(&mobjs[i]);
            memset(&mobjs[i].info, 0, sizeof(objinfo_t));
            continue;
        }

        if(!oldgs.mobjs[i].exists)
        {
            level_unplacemobj(&mobjs[i]);
            mobjs[i].info = newgs.mobjs[i];
            level_placemobj(&mobjs[i]);
            continue;
        }

        interpent(interptime, i);
    }
}
