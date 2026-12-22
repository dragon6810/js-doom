#include "special.h"

#include <assert.h>
#include <stdlib.h>
#include <string.h>

#include "player.h"
#include "rand.h"
#include "snd.h"
#include "think.h"

typedef enum
{
    DOORBEHAVIOR_OPENWAITCLOSE=0,
    DOORBEHAVIOR_OPENSTAY,
    DOORBEHAVIOR_CLOSESTAY,
    DOORBEHAVIOR_CLOSEWAIT30SOPEN,
} doorbehavior_e;

typedef struct
{
    thinker_t thinker;
    int state; // 1 -> raising, 0 -> waiting, -1 -> closing
    doorbehavior_e behavior;
    float waittimer;
    float speed;
    float bottom, top;
    sector_t *sector;
} doorthink_t;

typedef struct
{
    thinker_t thinker;
    int state; // 1 -> raising, 0 -> open, -1 -> lowering
    int oldstate;
    float waitduration;
    float waittimer;
    float speed;
    float bottom, top;
    bool perpetual;
    sector_t *sector;
} platthink_t;

typedef struct
{
    thinker_t thinker;
    float speed;
    float dest;
    int direction;
    bool docrush;
    bool dosound;
    bool holdwhendone;
    float lastsndtime;
    lumpinfo_t *finishtex;
    int finishspecial;
    sector_t* sector;
} floorthink_t;

typedef struct
{
    thinker_t thinker;
    float curspeed;
    float speed, crushspeed;
    float top;
    float bottom;
    int direction;
    int olddir;
    bool docrush;
    float lastsndtime;
    float lastcrushtime;
    sector_t* sector;
} crushthink_t;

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
        level_adjustplanes(thinker->sector, thinker->sector->floorheight);

        if(thinker->sector->ceilheight < thinker->top)
            return false;

        switch(thinker->behavior)
        {
        case DOORBEHAVIOR_OPENWAITCLOSE:
            thinker->waittimer = 150.0 / 35.0;
            thinker->sector->ceilheight = thinker->top;
            thinker->state = 0;
            return false;
        case DOORBEHAVIOR_OPENSTAY:
        case DOORBEHAVIOR_CLOSEWAIT30SOPEN:
            thinker->sector->ceilheight = thinker->top;
            thinker->state = -2;
            return false;
        default:
            return true;
        }
    case 0:
        thinker->waittimer -= ft;

        if(thinker->waittimer > 0)
            return false;
        
        switch(thinker->behavior)
        {
        case DOORBEHAVIOR_OPENWAITCLOSE:
            thinker->state = -1;
            sectorsound(thinker->sector, sfx_dorcls);
            return false;
        case DOORBEHAVIOR_CLOSEWAIT30SOPEN:
            thinker->state = -1;
            sectorsound(thinker->sector, sfx_doropn);
            return false;
        default:
            return true;
        }
    case -1:
        thinker->sector->ceilheight -= thinker->speed * ft;
        level_adjustplanes(thinker->sector, thinker->sector->floorheight);

        if(level_mobjstuckinsector(thinker->sector))
        {
            switch(thinker->behavior)
            {
            case DOORBEHAVIOR_OPENWAITCLOSE:
            case DOORBEHAVIOR_CLOSEWAIT30SOPEN:
                thinker->sector->ceilheight += thinker->speed * ft;
                thinker->state = 1;
                sectorsound(thinker->sector, sfx_doropn);
                return false;
            default:
                thinker->sector->ceilheight += thinker->speed * ft;
                return false;
            }
        }

        if(thinker->sector->ceilheight > thinker->bottom)
            return false;
            
        thinker->sector->ceilheight = thinker->bottom;
        switch(thinker->behavior)
        {
        case DOORBEHAVIOR_CLOSESTAY:
            thinker->state = -2;
            return false;
        case DOORBEHAVIOR_CLOSEWAIT30SOPEN:
            thinker->state = 0;
            thinker->waittimer = 30.0;
            return false;
        default:
            return true;
        }
    case -2:
        return false;
    default:
        return true;
    }
}

void doorthinkfree(doorthink_t* thinker)
{
    if(thinker->sector && thinker->sector->thinker == thinker)
        thinker->sector->thinker = NULL;
}

bool platthink(platthink_t* thinker, float ft, float progtime)
{
    thinker->sector->floormoved = true;

    switch(thinker->state)
    {
    case -1:
        thinker->sector->floorheight -= thinker->speed * ft;
        level_adjustplanes(thinker->sector, thinker->sector->floorheight + thinker->speed * ft);
        if(thinker->sector->floorheight <= thinker->bottom)
        {
            sectorsound(thinker->sector, sfx_pstop);
            if(thinker->perpetual)
                thinker->oldstate = 1;
            thinker->state = 0;
            thinker->waittimer = thinker->waitduration;
            thinker->sector->floorheight = thinker->bottom;
        }

        return false;
    case 0:
        if(thinker->waittimer == -1)
            return false;

        thinker->waittimer -= ft;

        if(thinker->waittimer <= 0)
        {
            sectorsound(thinker->sector, sfx_pstart);
            if(thinker->perpetual)
            {
                thinker->bottom = MIN(level_getlowestneighborfloor(thinker->sector), thinker->sector->floorheight);
                thinker->top = MAX(level_gethighestneighborfloor(thinker->sector), thinker->sector->floorheight);
                thinker->state = thinker->oldstate;
                thinker->oldstate = 0;
            }
            else
                thinker->state = 1;
        }

        return false;
    case 1:
        thinker->sector->floorheight += thinker->speed * ft;
        level_adjustplanes(thinker->sector, thinker->sector->floorheight - thinker->speed * ft);
        if(level_mobjstuckinsector(thinker->sector))
        {
            thinker->sector->floorheight -= thinker->speed * ft;
            thinker->state = -1;
            sectorsound(thinker->sector, sfx_pstart);
            return false;
        }

        if(thinker->sector->floorheight >= thinker->top)
        {
            thinker->sector->floorheight = thinker->top;
            sectorsound(thinker->sector, sfx_pstop);
            if(thinker->perpetual)
            {
                thinker->oldstate = -1;
                thinker->state = 0;
                thinker->waittimer = thinker->waitduration;
            }
            else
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

    if(thinker->direction && thinker->dosound && progtime - thinker->lastsndtime >= soundperiod)
    {
        sectorsound(thinker->sector, sfx_stnmov);
        thinker->lastsndtime = floorf(progtime / soundperiod) * soundperiod;
    }

    thinker->sector->floormoved = true;
    
    switch(thinker->direction)
    {
    case 1:
        thinker->sector->floorheight += thinker->speed * ft;
        level_adjustplanes(thinker->sector, thinker->sector->floorheight - thinker->speed * ft);
        if(!thinker->docrush && level_mobjstuckinsector(thinker->sector))
            thinker->sector->floorheight -= thinker->speed * ft;
        
        if(thinker->sector->floorheight >= thinker->dest)
        {
            thinker->sector->floorheight = thinker->dest;
            sectorsound(thinker->sector, sfx_pstop);
            if(thinker->finishtex)
                thinker->sector->floortex = thinker->finishtex;
            if(thinker->finishspecial != -1)
                thinker->sector->special= thinker->finishspecial;
            if(thinker->holdwhendone)
            {
                thinker->direction = 0;
                return false;
            }
            return true;
        }

        return false;
    case 0:
        return false;
    case -1:
        thinker->sector->floorheight -= thinker->speed * ft;
        level_adjustplanes(thinker->sector, thinker->sector->floorheight + thinker->speed * ft);
        
        if(thinker->sector->floorheight <= thinker->dest)
        {
            thinker->sector->floorheight = thinker->dest;
            sectorsound(thinker->sector, sfx_pstop);
            if(thinker->finishtex)
                thinker->sector->floortex = thinker->finishtex;
            if(thinker->finishspecial != -1)
                thinker->sector->special= thinker->finishspecial;
            if(thinker->holdwhendone)
            {
                thinker->direction = 0;
                return false;
            }
            return true;
        }

        return false;
    default:
        return true;
    }
}

void floorthinkfree(floorthink_t* thinker)
{
    if(thinker->sector && thinker->sector->thinker == thinker)
        thinker->sector->thinker = NULL;
}

bool crushthink(crushthink_t* thinker, float ft, float progtime)
{
    const float soundperiod = 8.0 / 35.0;
    const float crushperiod = 4.0 / 35.0;

    if(thinker->direction && progtime - thinker->lastsndtime >= soundperiod)
    {
        sectorsound(thinker->sector, sfx_stnmov);
        thinker->lastsndtime = floorf(progtime / soundperiod) * soundperiod;
    }

    if(level_mobjstuckinsector(thinker->sector) && thinker->direction == -1)
        thinker->curspeed = thinker->crushspeed;
    
    if(progtime - thinker->lastcrushtime >= crushperiod)
    {
        level_mobjcrushsector(thinker->sector);
        thinker->lastcrushtime = floorf(progtime / crushperiod) * crushperiod;
    }

    switch(thinker->direction)
    {
    case 1:
        thinker->sector->ceilheight += thinker->curspeed * ft;
        if(thinker->sector->ceilheight >= thinker->top)
        {
            thinker->sector->ceilheight = thinker->top;
            thinker->direction = -1;
        }
        level_adjustplanes(thinker->sector, thinker->sector->floorheight);
        break;
    case -1:
        thinker->sector->ceilheight -= thinker->curspeed * ft;
        if(thinker->sector->ceilheight <= thinker->bottom)
        {
            thinker->sector->ceilheight = thinker->bottom;
            thinker->direction = 1;
            thinker->curspeed = thinker->speed;
        }
        level_adjustplanes(thinker->sector, thinker->sector->floorheight);
        break;
    default:
        break;
    }

    return false;
}

void crushthinkfree(crushthink_t* thinker)
{
    if(thinker->sector && thinker->sector->thinker == thinker)
        thinker->sector->thinker = NULL;
}

bool special_applydoorspecial(object_t* user, sector_t* sec, int special)
{
    doorthink_t *think;

    if(special == 26 || special == 32)
        if(user && (!user->player || (!(user->player->info.flags & PFLAG_BLUCARD) && !(user->player->info.flags & PFLAG_BLUSKUL))))
            return false;
    if(special == 27 || special == 33)
        if(user && (!user->player || (!(user->player->info.flags & PFLAG_BLUCARD) && !(user->player->info.flags & PFLAG_YELSKUL))))
            return false;
    if(special == 28 || special == 34)
        if(user && (!user->player || (!(user->player->info.flags & PFLAG_BLUCARD) && !(user->player->info.flags & PFLAG_REDSKUL))))
            return false;
    
    switch(special)
    {
    case 1:
    case 4:
    case 26:
    case 27:
    case 28:
    case 29:
    case 63:
    case 90:
        if(sec->thinker && sec->thinker->func != doorthink)
            return false;
        else if(sec->thinker)
        {
            think = (doorthink_t*) sec->thinker;

            if(think->state == -2)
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
            think->speed = 2.0 * 35.0;
            think->sector = sec;
            think->behavior = DOORBEHAVIOR_OPENWAITCLOSE;
            return true;
        }

        if(sec->thinker)
            freethinker(sec->thinker);

        think = calloc(1, sizeof(doorthink_t));
        sec->thinker = think;

        think->thinker.func = (thinkfunc_t) doorthink;
        think->thinker.freefunc = (thinkfreefunc_t) doorthinkfree;
        think->state = 1;
        think->behavior = DOORBEHAVIOR_OPENWAITCLOSE;
        think->speed = 2.0 * 35.0;
        think->bottom = sec->ceilheight;
        think->top = level_getlowestneighborceil(sec) - 4;
        think->sector = sec;

        sectorsound(sec, sfx_doropn);
        addthinker(think);

        return true;
    case 2:
    case 31:
    case 32:
    case 33:
    case 34:
    case 46:
    case 61:
    case 86:
    case 103:
        if(sec->thinker)
            return false;

        think = calloc(1, sizeof(doorthink_t));
        sec->thinker = think;

        think->thinker.func = (thinkfunc_t) doorthink;
        think->thinker.freefunc = (thinkfreefunc_t) doorthinkfree;
        think->state = 1;
        think->behavior = DOORBEHAVIOR_OPENSTAY;
        think->speed = 2.0 * 35.0;
        think->bottom = sec->ceilheight;
        think->top = level_getlowestneighborceil(sec) - 4;
        think->sector = sec;

        sectorsound(sec, sfx_doropn);
        addthinker(think);

        return true;
    case 3:
    case 42:
    case 50:
    case 75:
        if(sec->thinker)
            return false;

        think = calloc(1, sizeof(doorthink_t));
        sec->thinker = think;

        think->thinker.func = (thinkfunc_t) doorthink;
        think->thinker.freefunc = (thinkfreefunc_t) doorthinkfree;
        think->state = -1;
        think->behavior = DOORBEHAVIOR_CLOSESTAY;
        think->speed = 2.0 * 35.0;
        think->bottom = sec->floorheight;
        think->top = level_getlowestneighborceil(sec) - 4;
        think->sector = sec;

        sectorsound(sec, sfx_dorcls);
        addthinker(think);

        return true;
    case 16:
    case 76:
        if(sec->thinker)
            return false;

        think = calloc(1, sizeof(doorthink_t));
        sec->thinker = think;

        think->thinker.func = (thinkfunc_t) doorthink;
        think->thinker.freefunc = (thinkfreefunc_t) doorthinkfree;
        think->state = -1;
        think->behavior = DOORBEHAVIOR_CLOSEWAIT30SOPEN;
        think->speed = 2.0 * 35.0;
        think->bottom = sec->floorheight;
        think->top = level_getlowestneighborceil(sec) - 4;
        think->sector = sec;

        sectorsound(sec, sfx_dorcls);
        addthinker(think);

        return true;
    default:
        return false;
    }
}

// frontofline can be null but then some wont work
bool special_applyfloorspecial(object_t* user, sector_t* sec, int special, sector_t* frontofline)
{
    floorthink_t *think;

    switch(special)
    {
    case 18:
    case 69:
        if(sec->thinker)
            return false;

        think = calloc(1, sizeof(floorthink_t));
        sec->thinker = think;

        think->thinker.func = (thinkfunc_t) floorthink;
        think->thinker.freefunc = (thinkfreefunc_t) floorthinkfree;
        think->speed = 1.0 * 35.0;
        think->direction = 1;
        think->dest = level_getnexthighestneighborfloor(sec)->floorheight;
        think->docrush = false;
        think->dosound = true;
        think->holdwhendone = false;
        think->finishtex = NULL;
        think->finishspecial = -1;
        think->sector = sec;

        addthinker(think);

        return true;
    case 20:
    case 22:
    case 47:
    case 68:
    case 95:
        if(sec->thinker)
            return false;
        if(!frontofline)
            return false;

        think = calloc(1, sizeof(floorthink_t));
        sec->thinker = think;

        think->thinker.func = (thinkfunc_t) floorthink;
        think->thinker.freefunc = (thinkfreefunc_t) floorthinkfree;
        think->speed = 0.5 * 35.0;
        think->direction = 1;
        think->dest = level_getnexthighestneighborfloor(sec)->floorheight;
        think->docrush = false;
        think->dosound = true;
        think->holdwhendone = false;
        think->finishtex = NULL;
        think->finishspecial = -1;
        think->sector = sec;

        sec->floortex = frontofline->floortex;
        sec->special = 0;

        addthinker(think);

        return true;
    case 5:
    case 24:
    case 64:
    case 91:
    case 101:
        if(sec->thinker)
            return false;

        think = calloc(1, sizeof(floorthink_t));
        sec->thinker = think;

        think->thinker.func = (thinkfunc_t) floorthink;
        think->thinker.freefunc = (thinkfreefunc_t) floorthinkfree;
        think->speed = 1.0 * 35.0;
        think->direction = 1;
        think->dest = level_getlowestneighborceilinclusive(sec);
        think->docrush = false;
        think->dosound = true;
        think->holdwhendone = false;
        think->finishtex = NULL;
        think->finishspecial = -1;
        think->sector = sec;

        addthinker(think);

        return true;
    case 56:
    case 94:
        if(sec->thinker)
            return false;

        think = calloc(1, sizeof(floorthink_t));
        sec->thinker = think;

        think->thinker.func = (thinkfunc_t) floorthink;
        think->thinker.freefunc = (thinkfreefunc_t) floorthinkfree;
        think->speed = 1.0 * 35.0;
        think->direction = 1;
        think->dest = level_getlowestneighborceilinclusive(sec) - 8;
        think->docrush = true;
        think->dosound = true;
        think->holdwhendone = false;
        think->finishtex = NULL;
        think->finishspecial = -1;
        think->sector = sec;

        addthinker(think);

        return true;
    case 55:
    case 65:
        if(sec->thinker)
            return false;

        think = calloc(1, sizeof(floorthink_t));
        sec->thinker = think;

        think->thinker.func = (thinkfunc_t) floorthink;
        think->thinker.freefunc = (thinkfreefunc_t) floorthinkfree;
        think->speed = 1.0 * 35.0;
        think->direction = 1;
        think->dest = level_getlowestneighborceilinclusive(sec) - 8;
        think->docrush = true;
        think->dosound = true;
        think->holdwhendone = false;
        think->finishtex = NULL;
        think->finishspecial = -1;
        think->sector = sec;

        addthinker(think);

        return true;
    case 58:
    case 92:
        if(sec->thinker)
            return false;

        think = calloc(1, sizeof(floorthink_t));
        sec->thinker = think;

        think->thinker.func = (thinkfunc_t) floorthink;
        think->thinker.freefunc = (thinkfreefunc_t) floorthinkfree;
        think->speed = 1.0 * 35.0;
        think->direction = 1;
        think->dest = sec->floorheight + 24;;
        think->docrush = false;
        think->dosound = true;
        think->holdwhendone = false;
        think->finishtex = NULL;
        think->finishspecial = -1;
        think->sector = sec;

        addthinker(think);

        return true;
    case 15:
    case 66:
        if(sec->thinker)
            return false;
        if(!frontofline)
            return false;

        think = calloc(1, sizeof(floorthink_t));
        sec->thinker = think;

        think->thinker.func = (thinkfunc_t) floorthink;
        think->thinker.freefunc = (thinkfreefunc_t) floorthinkfree;
        think->speed = 0.5 * 35.0;
        think->direction = 1;
        think->dest = sec->floorheight + 24;;
        think->docrush = false;
        think->dosound = true;
        think->holdwhendone = false;
        think->finishtex = NULL;
        think->finishspecial = -1;
        think->sector = sec;

        addthinker(think);

        sec->floortex = frontofline->floortex;

        return true;
    case 59:
    case 93:
        if(sec->thinker)
            return false;
        if(!frontofline)
            return false;

        think = calloc(1, sizeof(floorthink_t));
        sec->thinker = think;

        think->thinker.func = (thinkfunc_t) floorthink;
        think->thinker.freefunc = (thinkfreefunc_t) floorthinkfree;
        think->speed = 1.0 * 35.0;
        think->direction = 1;
        think->dest = sec->floorheight + 24;;
        think->docrush = false;
        think->dosound = true;
        think->holdwhendone = false;
        think->finishtex = NULL;
        think->finishspecial = -1;
        think->sector = sec;

        addthinker(think);

        sec->floortex = frontofline->floortex;
        sec->special = frontofline->special;

        return true;
    case 14:
    case 67:
        if(sec->thinker)
            return false;
        if(!frontofline)
            return false;

        think = calloc(1, sizeof(floorthink_t));
        sec->thinker = think;

        think->thinker.func = (thinkfunc_t) floorthink;
        think->thinker.freefunc = (thinkfreefunc_t) floorthinkfree;
        think->speed = 0.5 * 35.0;
        think->direction = 1;
        think->dest = sec->floorheight + 32;
        think->docrush = false;
        think->dosound = true;
        think->holdwhendone = false;
        think->finishtex = NULL;
        think->finishspecial = -1;
        think->sector = sec;

        addthinker(think);

        sec->floortex = frontofline->floortex;

        return true;
    case 23:
    case 38:
    case 60:
    case 82:
        if(sec->thinker)
            return false;

        think = calloc(1, sizeof(floorthink_t));
        sec->thinker = think;

        think->thinker.func = (thinkfunc_t) floorthink;
        think->thinker.freefunc = (thinkfreefunc_t) floorthinkfree;
        think->speed = 1.0 * 35.0;
        think->direction = -1;
        think->dest = level_getlowestneighborfloor(sec);
        think->docrush = false;
        think->dosound = true;
        think->holdwhendone = false;
        think->finishtex = NULL;
        think->finishspecial = -1;
        think->sector = sec;

        addthinker(think);

        return true;
    case 37:
    case 84:
        if(sec->thinker)
            return false;

        think = calloc(1, sizeof(floorthink_t));
        sec->thinker = think;

        think->thinker.func = (thinkfunc_t) floorthink;
        think->thinker.freefunc = (thinkfreefunc_t) floorthinkfree;
        think->speed = 1.0 * 35.0;
        think->direction = -1;
        think->dest = level_getlowestneighborfloor(sec);
        think->docrush = false;
        think->dosound = true;
        think->holdwhendone = false;
        think->finishtex = level_getlowestneighborfloorsec(sec)->floortex;
        think->finishspecial = level_getlowestneighborfloorsec(sec)->special;
        think->sector = sec;

        addthinker(think);

        return true;
    case 19:
    case 45:
    case 83:
    case 102:
        if(sec->thinker)
            return false;

        think = calloc(1, sizeof(floorthink_t));
        sec->thinker = think;

        think->thinker.func = (thinkfunc_t) floorthink;
        think->thinker.freefunc = (thinkfreefunc_t) floorthinkfree;
        think->speed = 1.0 * 35.0;
        think->direction = -1;
        think->dest = level_gethighestneighborfloor(sec);
        think->docrush = false;
        think->dosound = true;
        think->holdwhendone = false;
        think->finishtex = NULL;
        think->finishspecial = -1;
        think->sector = sec;

        addthinker(think);

        return true;
    case 36:
    case 70:
    case 71:
    case 98:
        if(sec->thinker)
            return false;

        think = calloc(1, sizeof(floorthink_t));
        sec->thinker = think;

        think->thinker.func = (thinkfunc_t) floorthink;
        think->thinker.freefunc = (thinkfreefunc_t) floorthinkfree;
        think->speed = 4.0 * 35.0;
        think->direction = -1;
        think->dest = level_gethighestneighborfloor(sec) + 8;
        think->docrush = false;
        think->dosound = true;
        think->holdwhendone = false;
        think->finishtex = NULL;
        think->finishspecial = -1;
        think->sector = sec;

        addthinker(think);

        return true;
    default:
        return false;
    }
}

static bool special_applystairspecial_r(object_t* user, sector_t* sec, int special, int targetheight, lumpinfo_t* floortex)
{
    int i;

    linedef_t *line;
    floorthink_t *think;

    if(sec->thinker)
        return false;
    if(sec->floortex != floortex)
        return false;
    
    think = calloc(1, sizeof(floorthink_t));
    sec->thinker = think;

    think->thinker.func = (thinkfunc_t) floorthink;
    think->thinker.freefunc = (thinkfreefunc_t) floorthinkfree;
    think->speed = 0.25 * TICRATE;
    think->dest = targetheight;
    think->direction = 1;
    think->docrush = false;
    think->dosound = true;
    think->holdwhendone = false;
    think->finishtex = NULL;
    think->finishspecial = -1;
    think->sector = sec;

    addthinker(think);

    for(i=0; i<sec->nlines; i++)
    {
        line = sec->lines[i];
        if(!line->front || line->front->sector != sec || !line->back || !line->back->sector)
            continue;
        special_applystairspecial_r(user, line->back->sector, special, targetheight + 8, floortex);
    }

    return true;
}

bool special_applystairspecial(object_t* user, sector_t* sec, int special)
{
    if(!user->player)
        return false;

    return special_applystairspecial_r(user, sec, special, sec->floorheight + 8, sec->floortex);
}

// does a encircle b?
static bool special_doessectorencircle(sector_t* a, sector_t* b)
{
    int i;
    
    linedef_t *line;

    for(i=0; i<b->nlines; i++)
    {
        line = b->lines[i];
        if(line->front && line->front->sector && line->front->sector != a && line->front->sector != b)
            return false;
        if(line->back && line->back->sector && line->back->sector != a && line->back->sector != b)
            return false;
    }

    return true;
}

bool special_applydonutspecial(object_t* user, sector_t* sec, int special)
{
    int i;

    linedef_t *line;
    sector_t *donutsec, *greatersec;
    floorthink_t *think;
    bool encircles;

    if(sec->thinker)
        return false;

    line = sec->lines[0];
    if(!sec->nlines || !line->front || !line->front || !line->front->sector || !line->back->sector)
        return false;
    if(line->front->sector != sec && line->back->sector != sec)
        return false;
    donutsec = line->front->sector == sec ? line->back->sector : line->front->sector;
    encircles = special_doessectorencircle(donutsec, sec);

    if(!encircles)
    {
        think = calloc(1, sizeof(floorthink_t));
        sec->thinker = think;
        think->thinker.func = (thinkfunc_t) floorthink;
        think->thinker.freefunc = (thinkfreefunc_t) floorthinkfree;
        think->speed = 0.5 * TICRATE;
        think->dest = donutsec->floorheight;
        think->direction = -1;
        think->docrush = false;
        think->dosound = true;
        think->holdwhendone = false;
        think->finishtex = donutsec->floortex;
        think->finishspecial = donutsec->special;
        think->sector = sec;
        addthinker(think);
        return true;
    }

    greatersec = NULL;
    for(i=0; i<donutsec->nlines; i++)
    {
        line = donutsec->lines[i];
        if(line->front && line->front->sector && line->front->sector != sec && line->front->sector != donutsec)
        {
            greatersec = line->front->sector;
            break;
        }
        if(line->back && line->back->sector && line->back->sector != sec && line->back->sector != donutsec)
        {
            greatersec = line->back->sector;
            break;
        }
    }
    if(!greatersec)
        return false;
    
    think = calloc(1, sizeof(floorthink_t));
    sec->thinker = think;
    think->thinker.func = (thinkfunc_t) floorthink;
    think->thinker.freefunc = (thinkfreefunc_t) floorthinkfree;
    think->speed = 0.5 * TICRATE;
    think->dest = greatersec->floorheight;
    think->direction = -1;
    think->docrush = false;
    think->dosound = true;
    think->holdwhendone = false;
    think->finishtex = greatersec->floortex;
    think->finishspecial = greatersec->special;
    think->sector = sec;
    addthinker(think);

    think = calloc(1, sizeof(floorthink_t));
    donutsec->thinker = think;
    think->thinker.func = (thinkfunc_t) floorthink;
    think->thinker.freefunc = (thinkfreefunc_t) floorthinkfree;
    think->speed = 0.5 * TICRATE;
    think->dest = greatersec->floorheight;
    think->direction = 1;
    think->docrush = false;
    think->dosound = true;
    think->holdwhendone = false;
    think->finishtex = greatersec->floortex;
    think->finishspecial = greatersec->special;
    think->sector = donutsec;
    addthinker(think);

    return true;
}

bool special_applycrushspecial(object_t* user, sector_t* sec, int special)
{
    crushthink_t *think;

    switch(special)
    {
    case 25:
    case 73:
        if(sec->thinker)
        {
            if(sec->thinker->func != crushthink || ((crushthink_t*)sec->thinker)->direction)
                return false;
            think = sec->thinker;
            think->direction = think->olddir;
            think->olddir = 0;
            think->speed = think->curspeed = TICRATE;
            think->crushspeed = TICRATE / 8.0;
            return true;
        }
        else
        {
            think = calloc(1, sizeof(crushthink_t));
            sec->thinker = think;
            think->thinker.func = (thinkfunc_t) crushthink;
            think->thinker.freefunc = (thinkfreefunc_t) crushthinkfree;
            think->speed = think->curspeed = TICRATE;
            think->crushspeed = TICRATE / 8.0;
            think->bottom = sec->floorheight + 8;
            think->top = sec->ceilheight;
            think->direction = think->olddir = -1;
            think->docrush = true;
            think->lastsndtime = think->lastcrushtime = 0;
            think->sector = sec;
            addthinker(think);
            return true;
        }
    case 6:
    case 77:
         if(sec->thinker)
        {
            if(sec->thinker->func != crushthink || ((crushthink_t*)sec->thinker)->direction)
                return false;
            think = sec->thinker;
            think->direction = think->olddir;
            think->olddir = 0;
            think->speed = think->curspeed = 2.0 * TICRATE;
            think->crushspeed = 2.0 * TICRATE;
            return true;
        }
        else
        {
            think = calloc(1, sizeof(crushthink_t));
            sec->thinker = think;
            think->thinker.func = (thinkfunc_t) crushthink;
            think->thinker.freefunc = (thinkfreefunc_t) crushthinkfree;
            think->speed = think->curspeed = 2.0 * TICRATE;
            think->crushspeed = 2.0 * TICRATE;
            think->bottom = sec->floorheight + 8;
            think->top = sec->ceilheight;
            think->direction = think->olddir = -1;
            think->docrush = true;
            think->lastsndtime = think->lastcrushtime = 0;
            think->sector = sec;
            addthinker(think);
            return true;
        }
    case 57:
    case 74:
        if(!sec->thinker)
            return true;
        if(sec->thinker->func != crushthink || !((crushthink_t*)sec->thinker)->direction)
            return false;
        ((crushthink_t*)sec->thinker)->olddir = ((crushthink_t*)sec->thinker)->direction;
        ((crushthink_t*)sec->thinker)->direction = 0;
        return true;
    default:
        return false;
    }
}

static int special_brightestneighbor(sector_t* sec)
{
    int i;

    int brightest;

    brightest = -1;

    for(i=0; i<sec->nlines; i++)
    {
        if(sec->lines[i]->front && sec->lines[i]->front->sector && sec->lines[i]->front->sector != sec)
            brightest = MAX(brightest, sec->lines[i]->front->sector->light);
        if(sec->lines[i]->back && sec->lines[i]->back->sector && sec->lines[i]->back->sector != sec)
            brightest = MAX(brightest, sec->lines[i]->back->sector->light);
    }

    return brightest;
}

static int special_darkestneighbor(sector_t* sec)
{
    int i;

    int darkest;

    darkest = 999;

    for(i=0; i<sec->nlines; i++)
    {
        if(sec->lines[i]->front && sec->lines[i]->front->sector && sec->lines[i]->front->sector != sec)
            darkest = MIN(darkest, sec->lines[i]->front->sector->light);
        if(sec->lines[i]->back && sec->lines[i]->back->sector && sec->lines[i]->back->sector != sec)
            darkest = MIN(darkest, sec->lines[i]->back->sector->light);
    }

    if(darkest == 999)
        return -1;
    return darkest;
}

bool special_applylightspecial(object_t* user, sector_t* sec, int special)
{
    int newlight;

    newlight = -1;
    switch(special)
    {
    case 13:
    case 81:
        newlight = 255;
        break;
    case 12:
        newlight = special_brightestneighbor(sec);
        break;
    case 35:
    case 79:
        newlight = 0;
        break;
    case 104:
        newlight = special_darkestneighbor(sec);
        break;
    default:
        return false;
    }

    if(newlight < 0)
        return false;
    
    sec->light = newlight;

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

static texture_t* special_otherswitch(texture_t* tex)
{
    char name[9];

    if(!tex || strncasecmp(tex->name, "SW", 2) || (tex->name[2] != '1' && tex->name[2] != '2'))
        return NULL;

    strcpy(name, tex->name);
    name[2] = name[2] == '1' ? '2' : '1';

    return tex_find(name);
}

static void special_switchtex(linedef_t* line, bool switchback)
{
    int i;

    texture_t **slots[3];
    texture_t *other;
    buttonthink_t *think;
    sound_e sound;

    sound = line->special == 11 ? sfx_swtchx : sfx_swtchn;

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
    switch(special)
    {
    case 29:
    case 42:
    case 61:
    case 63:
    case 103:
        return special_switch(user, line, special);
    default:
        assert(line->front && line->front->sector && line->back && line->back->sector && "door special on one-sided line");
        return special_applydoorspecial(user, line->back->sector, special);
    }
}

bool special_switch(object_t* user, linedef_t* line, int special)
{
    int i;

    sector_t *sec, *front;
    bool any, switchback;

    switch(special)
    {
    case 42:
    case 45:
    case 60:
    case 61:
    case 62:
    case 63:
    case 64:
    case 65:
    case 66:
    case 67:
    case 68:
    case 69:
    case 70:
        switchback = true;
        break;
    default:
        switchback = false;
        break;
    }

    front = line->front ? line->front->sector : NULL;

    any = false;
    for(i=0, sec=sectors; i<nsectors; i++, sec++)
    {
        if(sec->tag != line->tag)
            continue;

        switch(special)
        {
        case 7:
            any = special_applystairspecial(user, sec, special) || any;
            break;
        case 9:
            any = special_applydonutspecial(user, sec, special) || any;
            break;
        case 21:
        case 62:
            any = special_plat(user, sec, special) || any;
            break;
        default:
            any = special_applydoorspecial(user, sec, special) || special_applyfloorspecial(user, sec, special, front) || any;
            break;
        }
    }

    if(!any)
        return false;

    special_switchtex(line, switchback);
    if(!switchback)
        line->special = 0;

    return true;
}

bool special_plat(object_t* user, sector_t* sec, int special)
{
    platthink_t *think;

    if(!user || !user->player)
    {
        switch(special)
        {
        case 88:
            break;
        default:
            return false;
        }
    }

    switch(special)
    {
    case 10:
    case 21:
    case 53:
    case 54:
    case 87:
    case 89:
    case 62:
    case 88:
        break;
    default:
        return false;
    }

    switch(special)
    {
    case 53:
    case 87:
        if(sec->thinker)
        {
            think = (platthink_t*) sec->thinker;
            if(think->thinker.func == platthink && think->perpetual)
            {
                if(think->state != 0 || think->waittimer != -1)
                    return false;
                think->state = think->oldstate;
                think->oldstate = 0;
                return true;
            }
            else
                return false;
        }

        think = calloc(1, sizeof(platthink_t));
        sec->thinker = think;

        think->thinker.func = (thinkfunc_t) platthink;
        think->thinker.freefunc = (thinkfreefunc_t) platthinkfree;
        think->state = prand() & 1 ? 1 : -1;
        think->oldstate = 0;
        think->waitduration = 3.0;
        think->speed = 1.0 * 35.0;
        think->bottom = MIN(level_getlowestneighborfloor(sec), sec->floorheight);
        think->top = MAX(level_gethighestneighborfloor(sec), sec->floorheight);
        think->sector = sec;
        think->perpetual = true;

        sectorsound(sec, sfx_pstart);
        addthinker(think);

        break;
    case 54:
    case 89:
        if(!sec->thinker)
            return true;
        if(sec->thinker->func != platthink || !((platthink_t*)sec->thinker)->perpetual)
            return false;
        
        sectorsound(sec, sfx_pstop);
        if(((platthink_t*)sec->thinker)->state)
            ((platthink_t*)sec->thinker)->oldstate = ((platthink_t*)sec->thinker)->state;
        ((platthink_t*)sec->thinker)->state = 0;
        ((platthink_t*)sec->thinker)->waittimer = -1;

        return true;
    default:
        break;
    }

    if(sec->thinker)
    {
        think = (platthink_t*) sec->thinker;
        if(think->thinker.func == platthink && !think->perpetual)
        {
            if(think->state == 0)
                think->state = -1;
            else
                think->state = -think->state;
            return true;
        }
        else
            return false;
    }

    think = calloc(1, sizeof(platthink_t));
    sec->thinker = think;

    think->thinker.func = (thinkfunc_t) platthink;
    think->thinker.freefunc = (thinkfreefunc_t) platthinkfree;
    think->state = -1;
    think->oldstate = 0;
    think->waitduration = 3.0;
    think->speed = 4.0 * 35.0;
    think->bottom = level_getlowestneighborfloor(sec);
    think->top = sec->floorheight;
    think->sector = sec;
    think->perpetual = false;

    sectorsound(sec, sfx_pstart);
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
