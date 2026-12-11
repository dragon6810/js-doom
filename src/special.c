#include "special.h"

#include <assert.h>
#include <stdlib.h>
#include <string.h>

#include "player.h"
#include "snd.h"
#include "think.h"

typedef struct
{
    thinker_t thinker;
    int state; // 1 -> raising, 0 -> open, -1 -> closing
    float openduration;
    float opentimer;
    float speed;
    float bottom, top;
    bool stayopen;
    sector_t *sector;
} doorthink_t;

typedef struct
{
    thinker_t thinker;
    int state; // 1 -> raising, 0 -> open, -1 -> lowering
    float waitduration;
    float waittimer;
    float speed;
    float bottom, top;
    sector_t *sector;
} platthink_t;

typedef struct
{
    thinker_t thinker;
    float speed;
    float bottom;
    float lastsndtime;
    sector_t* sector;
} floorthink_t;

// 35 tics
#define BUTTONTIME 1.0

typedef struct
{
    thinker_t thinker;
    float timer;
    linedef_t *line;
    texture_t **slot; // the front side texture to put back
    texture_t *tex;
} buttonthink_t;

static void sectorsound(sector_t *sec, sound_e sfxid)
{
    linedef_t *line;
    float x, y;

    line = sec->lines[0];
    x = (line->v1->x + line->v2->x) * 0.5f;
    y = (line->v1->y + line->v2->y) * 0.5f;

    snd_queuepos(sfxid, x, y);
}

bool doorthink(doorthink_t* thinker, float ft, float progtime)
{
    switch(thinker->state)
    {
    case 1:
        thinker->sector->ceilheight += thinker->speed * ft;

        if(thinker->sector->ceilheight >= thinker->top)
        {
            thinker->opentimer = thinker->openduration;
            thinker->sector->ceilheight = thinker->top;
            thinker->state = 0;
        }

        return false;
    case 0:
        thinker->opentimer -= ft;

        if(thinker->opentimer <= 0 && !thinker->stayopen)
        {
            thinker->state = -1;
            sectorsound(thinker->sector, sfx_dorcls);
        }

        return false;
    case -1:

        thinker->sector->ceilheight -= thinker->speed * ft;

        if(level_mobjstuckinsector(thinker->sector))
        {
            thinker->sector->ceilheight += thinker->speed * ft;
            thinker->state = 1;
            sectorsound(thinker->sector, sfx_doropn);
        }
        else if(thinker->sector->ceilheight <= thinker->bottom)
        {
            thinker->sector->ceilheight = thinker->bottom;
            return true;
        }

        return false;
    default:
        assert(0 && "bad doorthink_t state");
        break;
    }

    return false;
}

void doorthinkfree(doorthink_t* thinker)
{
    if(thinker->sector && thinker->sector->thinker == thinker)
        thinker->sector->thinker = NULL;
}

bool platthink(platthink_t* thinker, float ft, float progtime)
{
    switch(thinker->state)
    {
    case -1:
        thinker->sector->floorheight -= thinker->speed * ft;
        if(thinker->sector->floorheight <= thinker->bottom)
        {
            thinker->state = 0;
            thinker->waittimer = thinker->waitduration;
            thinker->sector->floorheight = thinker->bottom;
            sectorsound(thinker->sector, sfx_pstop);
        }

        return false;
    case 0:
        thinker->waittimer -= ft;

        if(thinker->waittimer <= 0)
        {
            thinker->state = 1;
            sectorsound(thinker->sector, sfx_pstart);
        }

        return false;
    case 1:
        thinker->sector->floorheight += thinker->speed * ft;

        if(thinker->sector->floorheight >= thinker->top)
        {
            thinker->sector->floorheight = thinker->top;
            sectorsound(thinker->sector, sfx_pstop);
            return true;
        }

        return false;
    default:
        assert(0 && "bad platthink_t state");
        break;
    }

    return false;
}

void platthinkfree(platthink_t* thinker)
{
    if(thinker->sector && thinker->sector->thinker == thinker)
        thinker->sector->thinker = NULL;
}

bool floorthink(floorthink_t* thinker, float ft, float progtime)
{
    const float soundperiod = 8.0 / 35.0;

    if(progtime - thinker->lastsndtime >= soundperiod)
    {
        sectorsound(thinker->sector, sfx_stnmov);
        thinker->lastsndtime = floorf(progtime / soundperiod) * soundperiod;
    }
    
    thinker->sector->floorheight -= thinker->speed * ft;
    if(thinker->sector->floorheight <= thinker->bottom)
    {
        thinker->sector->floorheight = thinker->bottom;
        sectorsound(thinker->sector, sfx_pstop);
        return true;
    }

    return false;
}

void floorthinkfree(floorthink_t* thinker)
{
    if(thinker->sector && thinker->sector->thinker == thinker)
        thinker->sector->thinker = NULL;
}

bool special_doorsec(object_t* user, sector_t* sec, int special)
{
    doorthink_t *think;
    bool stayopen;

    if(special == 26 || special == 32)
        if(!user->player || (!(user->player->info.flags & PFLAG_BLUCARD) && !(user->player->info.flags & PFLAG_BLUSKUL)))
            return false;
    if(special == 27 || special == 33)
        if(!user->player || (!(user->player->info.flags & PFLAG_YELCARD) && !(user->player->info.flags & PFLAG_YELSKUL)))
            return false;
    if(special == 28 || special == 34)
        if(!user->player || (!(user->player->info.flags & PFLAG_REDCARD) && !(user->player->info.flags & PFLAG_REDSKUL)))
            return false;

    stayopen = false;
    switch (special)
    {
    case 2:
    case 31:
    case 32:
    case 33:
    case 34:
    case 61:
    case 103:
        stayopen = true;
        break;
    default:
        break;
    }

    if(sec->thinker && sec->thinker->func == doorthink)
    {
        think = (doorthink_t*) sec->thinker;

        if(think->stayopen)
            return false;

        think->thinker.func = (thinkfunc_t) doorthink;
        think->thinker.freefunc = (thinkfreefunc_t) doorthinkfree;
        switch(think->state)
        {
        case 1:
            think->state = -1;
            break;
        case 0:
            think->state = -1;
            sectorsound(sec, sfx_dorcls);
            break;
        case -1:
            think->state = 1;
            sectorsound(sec, sfx_doropn);
            break;
        }
        think->openduration = 150.0 / 35.0;
        think->speed = 2.0 * 35.0;
        think->sector = sec;
    }
    else
    {
        if(sec->thinker)
            freethinker(sec->thinker);

        think = calloc(1, sizeof(doorthink_t));
        sec->thinker = think;

        think->thinker.func = (thinkfunc_t) doorthink;
        think->thinker.freefunc = (thinkfreefunc_t) doorthinkfree;
        think->state = 1;
        think->openduration = 150.0 / 35.0;
        think->speed = 2.0 * 35.0;
        think->bottom = sec->ceilheight;
        think->top = level_getlowestneighborceil(sec) - 4;
        think->sector = sec;
        think->stayopen = stayopen;

        sectorsound(sec, sfx_doropn);
        addthinker(think);
    }

    return true;
}

static void linesound(linedef_t* line, sound_e sfxid)
{
    float x, y;

    x = (line->v1->x + line->v2->x) * 0.5f;
    y = (line->v1->y + line->v2->y) * 0.5f;

    snd_queuepos(sfxid, x, y);
}

bool buttonthink(buttonthink_t* thinker, float ft, float progtime)
{
    thinker->timer -= ft;
    if(thinker->timer > 0)
        return false;

    *thinker->slot = thinker->tex;
    linesound(thinker->line, sfx_swtchn);

    return true;
}

void special_unload(void)
{
    thinker_t *thinker, *next;

    for(thinker=thinkers; thinker; thinker=next)
    {
        next = thinker->next;
        if(thinker->func == (thinkfunc_t) buttonthink)
            freethinker(thinker);
    }
}

static buttonthink_t* special_findbutton(linedef_t* line)
{
    thinker_t *thinker;

    for(thinker=thinkers; thinker; thinker=thinker->next)
        if(thinker->func == (thinkfunc_t) buttonthink && ((buttonthink_t*) thinker)->line == line)
            return (buttonthink_t*) thinker;

    return NULL;
}

// SW1xxx <-> SW2xxx, NULL if tex isn't a switch
static texture_t* special_otherswitch(texture_t* tex)
{
    char name[9];

    if(!tex || strncasecmp(tex->name, "SW", 2) || (tex->name[2] != '1' && tex->name[2] != '2'))
        return NULL;

    strcpy(name, tex->name);
    name[2] = name[2] == '1' ? '2' : '1';

    return tex_find(name);
}

// call once the line's action has started
static void special_switchtex(linedef_t* line, bool switchback)
{
    int i;

    texture_t **slots[3];
    texture_t *other;
    buttonthink_t *think;
    sound_e sound;

    sound = line->special == 11 ? sfx_swtchx : sfx_swtchn;
    if(!switchback)
        line->special = 0;

    // pressed again before it switched back: keep it on for longer
    if((think = special_findbutton(line)))
    {
        think->timer = BUTTONTIME;
        linesound(line, sound);
        return;
    }

    if(!line->front)
        return;

    slots[0] = &line->front->upper;
    slots[1] = &line->front->mid;
    slots[2] = &line->front->lower;
    for(i=0; i<3; i++)
        if((other = special_otherswitch(*slots[i])))
            break;
    if(i >= 3)
        return;

    if(switchback)
    {
        think = calloc(1, sizeof(buttonthink_t));
        think->thinker.func = (thinkfunc_t) buttonthink;
        think->timer = BUTTONTIME;
        think->line = line;
        think->slot = slots[i];
        think->tex = *slots[i];
        addthinker(think);
    }

    *slots[i] = other;
    linesound(line, sound);
}

bool special_door(object_t* user, linedef_t* line, int special)
{
    int i;

    sector_t *sec;
    bool any, switchback;

    switch(special)
    {
    case 29:
    case 103:
        switchback = false;
        break;
    case 42:
    case 61:
    case 63:
        switchback = true;
        break;
    default:
        assert(line->front && line->front->sector && line->back && line->back->sector && "door special on one-sided line");
        return special_doorsec(user, line->back->sector, special);
    }

    any = false;
    for(i=0, sec=sectors; i<nsectors; i++, sec++)
    {
        if(sec->tag != line->tag)
            continue;
        any = special_doorsec(user, sec, special) || any;
    }
    
    if(any)
        special_switchtex(line, switchback);

    return any;
}

bool special_plat(object_t* user, sector_t* sec, int special)
{
    platthink_t *think;

    if(sec->thinker)
        return false;

    think = calloc(1, sizeof(platthink_t));
    sec->thinker = think;

    think->thinker.func = (thinkfunc_t) platthink;
    think->thinker.freefunc = (thinkfreefunc_t) platthinkfree;
    think->state = -1;
    think->waitduration = 105.0 / 35.0;
    think->speed = 4.0 * 35.0;
    think->bottom = level_getlowestneighborfloor(sec);
    think->top = sec->floorheight;
    think->sector = sec;

    sectorsound(sec, sfx_pstart);
    addthinker(think);

    return true;
}

bool special_floorlower(object_t* user, sector_t* sec, int special)
{
    floorthink_t *think;

    if(sec->thinker)
        return false;

    think = calloc(1, sizeof(floorthink_t));
    sec->thinker = think;

    think->thinker.func = (thinkfunc_t) floorthink;
    think->thinker.freefunc = (thinkfreefunc_t) floorthinkfree;
    think->speed = 35.0;
    switch(special)
    {
    case 36:
        think->speed *= 4;
        break;
    default:
        break;
    }
    think->bottom = level_gethighestneighborfloor(sec) + 8;
    think->sector = sec;

    addthinker(think);

    return true;
}

bool special_teleport(object_t* user, sector_t* sec, int special, bool frombehind)
{
    object_t *dest, *fog;

    if(!(dest = sec->teleportdest) || frombehind)
        return false;

    snd_queuepos(sfx_telept, user->info.x, user->info.y);
    snd_queuepos(sfx_telept, dest->info.x, dest->info.y);

    fog = &mobjs[level_findnewedict()];
    if(fog >= mobjs)
    {
        memset(fog, 0, sizeof(*fog));
        fog->info.exists = true;
        fog->info.type = MT_TFOG;
        fog->info.x = user->info.x;
        fog->info.y = user->info.y;
        fog->info.z = user->info.z;
        fog->info.angle = user->info.angle;
        fog->info.flags = mobjinfo[MT_TFOG].flags;
        fog->info.height = mobjinfo[MT_TFOG].height;
        fog->info.state = mobjinfo[fog->info.type].spawnstate;
        fog->info.health = mobjinfo[fog->info.type].spawnhealth;

        level_placemobj(fog);
        level_addmobjthinker(fog);
    }

    fog = &mobjs[level_findnewedict()];
    if(fog >= mobjs)
    {
        memset(fog, 0, sizeof(*fog));
        fog->info.exists = true;
        fog->info.type = MT_TFOG;
        fog->info.x = dest->info.x + 20 * ANGCOS(dest->info.angle);
        fog->info.y = dest->info.y + 20 * ANGSIN(dest->info.angle);
        fog->info.z = dest->info.z;
        fog->info.angle = dest->info.angle;
        fog->info.flags = mobjinfo[MT_TFOG].flags;
        fog->info.height = mobjinfo[MT_TFOG].height;
        fog->info.state = mobjinfo[fog->info.type].spawnstate;
        fog->info.health = mobjinfo[fog->info.type].spawnhealth;

        level_placemobj(fog);
        level_addmobjthinker(fog);
    }
    
    level_telefrag(dest->info.x, dest->info.y, mobjinfo[dest->info.type].radius, user);
    user->info.x = dest->info.x;
    user->info.y = dest->info.y;
    user->info.z = dest->info.z;
    user->info.xvel = user->info.yvel = user->info.zvel = 0;
    user->info.angle = dest->info.angle;

    if(user->player)
        player_queuesetangle(user->player, dest->info.angle);

    if(user->ssector)
    {
        level_unplacemobj(user);
        level_placemobj(user);
    }

    return true;
}
