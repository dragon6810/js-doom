#include "respawner.h"

#include <string.h>

#include "level.h"
#include "snd.h"
#include "think.h"

#define RESPAWN_TICS (30 * TICRATE)

respawner_t respawners[MAX_RESPAWNER] = {};

static thinker_t respawnerthinker;

static bool respawner_think(thinker_t* thinker, float ft, float progtime);

void respawner_clear(void)
{
    static bool added = false;
    int i;

    memset(respawners, 0, sizeof(respawners));
    for(i=0; i<MAX_RESPAWNER; i++)
        respawners[i].tics = -1;

    if(!added)
    {
        respawnerthinker.func = respawner_think;
        respawnerthinker.freefunc = NULL;
        addthinker(&respawnerthinker);
        added = true;
    }
}

void respawner_respawn(respawner_t* respawner)
{
    int edict;
    object_t *mobj;

    snd_queuepos(sfx_itmbk, respawner->x, respawner->y);

    edict = level_findnewedict();
    if(edict == -1)
    {
        printf("WARNING: respawn failed because edict was full.\n");
        return;
    }

    mobj = &mobjs[edict];
    memset(mobj, 0, sizeof(*mobj));
    mobj->info.exists = true;
    mobj->info.type = respawner->type;
    mobj->info.x = respawner->x;
    mobj->info.y = respawner->y;
    mobj->info.angle = respawner->angle;
    mobj->spawnflags = respawner->spawnflags;
    mobj->info.flags = mobjinfo[respawner->type].flags;
    mobj->info.height = mobjinfo[respawner->type].height;
    mobj->info.state = mobjinfo[mobj->info.type].spawnstate;
    mobj->info.health = mobjinfo[mobj->info.type].spawnhealth;
    level_placemobj(mobj);
    mobj->info.z = mobj->ssector->sector->floorheight;
    level_addmobjthinker(mobj);

    edict = level_findnewedict();
    if(edict == -1)
        return;
    
    mobj = &mobjs[edict];
    memset(mobj, 0, sizeof(*mobj));
    mobj->info.exists = true;
    mobj->info.type = MT_TFOG;
    mobj->info.x = respawner->x;
    mobj->info.y = respawner->y;
    mobj->info.angle = respawner->angle;
    mobj->spawnflags = 0;
    mobj->info.flags = mobjinfo[MT_TFOG].flags;
    mobj->info.height = mobjinfo[MT_TFOG].height;
    mobj->info.state = mobjinfo[MT_TFOG].spawnstate;
    mobj->info.health = mobjinfo[MT_TFOG].spawnhealth;
    level_placemobj(mobj);
    mobj->info.z = mobj->ssector->sector->floorheight;
    level_addmobjthinker(mobj);
}

static bool respawner_think(thinker_t* thinker, float ft, float progtime)
{
    int i;

    for(i=0; i<MAX_RESPAWNER; i++)
    {
        if(respawners[i].tics == -1)
            continue;

        if(respawners[i].tics > 0)
        {
            respawners[i].tics--;
            continue;
        }

        respawner_respawn(&respawners[i]);
        respawners[i].tics = -1;
    }

    return false;
}

void respawner_queue(object_t* obj)
{
    int i;

    for(i=0; i<MAX_RESPAWNER; i++)
        if(respawners[i].tics == -1)
            break;

    if(i >= MAX_RESPAWNER)
        return;

    respawners[i].tics = RESPAWN_TICS;
    respawners[i].type = obj->info.type;
    respawners[i].x = obj->info.x;
    respawners[i].y = obj->info.y;
    respawners[i].angle = obj->info.angle;
    respawners[i].spawnflags = obj->spawnflags;
}