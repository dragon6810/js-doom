#include "move.h"

#include "player.h"
#include "rand.h"
#include "snd.h"

void move(object_t* mobj, float ft)
{
    move_xy(mobj, ft);
    move_z(mobj, ft);
}

bool collided;
object_t *movemobj;

#define SLIDEGAP 0.03

static linedef_t *slideline;
static float slidedist;

float move_gravity = 1225;
float move_aircontrol = 0.1;

static void move_explodemissile(void)
{
    movemobj->info.xvel = movemobj->info.yvel = movemobj->info.zvel = 0;
    movemobj->info.flags &= ~MF_MISSILE;
    level_setmobjstate(movemobj, mobjinfo[movemobj->info.type].deathstate);
    if(mobjinfo[movemobj->info.type].deathsound)
        snd_queueedict(mobjinfo[movemobj->info.type].deathsound, movemobj - mobjs);
}

static void move_validposline(linedef_t* line)
{
    float lower, upper;

    if(collided)
        return;

    if(!line->front && !line->back)
        return;

    if(!line->front || !line->back)
    {
        collided = true;
        return;
    }

    if(!(movemobj->info.flags & MF_MISSILE)
    && ((line->flags & LINEDEF_BLOCKALL) || (!movemobj->player && (line->flags & LINEDEF_BLOCKMONSTERS))))
    {
        collided = true;
        return;
    }

    lower = level_linelower(line);
    upper = level_lineupper(line);

    if(upper - lower < movemobj->info.height
    || upper - movemobj->info.z < movemobj->info.height
    || lower - movemobj->info.z > 24)
    {
        collided = true;
        return;
    }
}

static void move_validposmobj(object_t* mobj)
{
    if(collided)
        return;

    if(!(mobj->info.flags & MF_SOLID))
        return;
    
    if(mobj == movemobj)
        return;

    if((movemobj->info.flags & MF_MISSILE) && mobj - mobjs == movemobj->info.attacker)
        return;
    
    if(movemobj->info.flags & MF_MISSILE)
    {
        if(movemobj->info.z > mobj->info.z + mobj->info.height)
            return;
        if(movemobj->info.z + movemobj->info.height < mobj->info.z)
            return;
    }

    if(movemobj->info.flags & MF_MISSILE)
        level_damagemobj(mobj, mobjinfo[movemobj->info.type].damage * ((prand() & 7) + 1), movemobj, movemobj->info.attacker != -1 ? &mobjs[movemobj->info.attacker] : NULL);

    collided = true;
}

bool move_validpos(object_t* mobj, float x, float y)
{
    movemobj = mobj;
    collided = false;
    level_thingcollisions(x, y, mobjinfo[mobj->info.type].radius, move_validposline, move_validposmobj);
    return !collided;
}

static bool player_slidecollider(float x1, float y1, float x2, float y2, linedef_t* line, float t)
{
    float floorheight, ceilheight;

    if(!line->front && !line->back)
        return false;

    if(!line->front || !line->back)
    {
        if(level_lineside(line, movemobj->info.x, movemobj->info.y))
            return false;
        goto hit;
    }

    if(line->flags & LINEDEF_BLOCKALL)
        goto hit;

    floorheight = level_linelower(line);
    ceilheight = level_lineupper(line);

    if(floorheight - movemobj->info.z > 24)
        goto hit;

    if(ceilheight - floorheight < movemobj->info.height)
        goto hit;

    if(ceilheight - movemobj->info.z < movemobj->info.height)
        goto hit;

    return false;

hit:
    if(t < slidedist)
    {
        slidedist = t;
        slideline = line;
    }

    return true;
}

static bool move_try(object_t* mobj, float x, float y)
{
    if(!move_validpos(mobj, x, y))
        return false;

    level_unplacemobj(mobj);
    mobj->info.x = x;
    mobj->info.y = y;
    level_placemobj(mobj);

    return true;
}

static void move_slide(object_t* mobj, float ft)
{
    int i;
    float radius;
    float velx, vely;
    float leadx, leady, trailx, traily;
    float linex, liney, normx, normy, len, dot;

    radius = mobjinfo[mobj->info.type].radius;
    velx = mobj->info.xvel * ft;
    vely = mobj->info.yvel * ft;

    for(i=0; i<3; i++)
    {
        leadx = mobj->info.x + (velx > 0 ? radius : -radius);
        trailx = mobj->info.x - (velx > 0 ? radius : -radius);
        leady = mobj->info.y + (vely > 0 ? radius : -radius);
        traily = mobj->info.y - (vely > 0 ? radius : -radius);

        slideline = NULL;
        slidedist = INFINITY;
        level_traverseline(leadx, leady, leadx+velx, leady+vely, false, player_slidecollider, NULL);
        level_traverseline(trailx, leady, trailx+velx, leady+vely, false, player_slidecollider, NULL);
        level_traverseline(leadx, traily, leadx+velx, traily+vely, false, player_slidecollider, NULL);

        if(!slideline)
            break;

        linex = slideline->v2->x - slideline->v1->x;
        liney = slideline->v2->y - slideline->v1->y;
        len = magnitude(linex, liney);
        linex /= len;
        liney /= len;

        normx = -liney;
        normy = linex;
        if(normx * velx + normy * vely > 0)
        {
            normx = -normx;
            normy = -normy;
        }

        if(!move_try(mobj, mobj->info.x + velx * slidedist + normx * SLIDEGAP, mobj->info.y + vely * slidedist + normy * SLIDEGAP))
            break;

        dot = (velx * linex + vely * liney) * (1.0 - slidedist);
        velx = linex * dot;
        vely = liney * dot;

        dot = mobj->info.xvel * linex + mobj->info.yvel * liney;
        mobj->info.xvel = linex * dot;
        mobj->info.yvel = liney * dot;

        if(move_try(mobj, mobj->info.x + velx, mobj->info.y + vely))
            return;
    }

    if(move_try(mobj, mobj->info.x, mobj->info.y + vely))
        mobj->info.xvel = 0;
    else if(move_try(mobj, mobj->info.x + velx, mobj->info.y))
        mobj->info.yvel = 0;
    else
        mobj->info.xvel = mobj->info.yvel = 0;
}

void move_xy(object_t* mobj, float ft)
{
    float remx, remy, tryx, tryy;
    float framefric;
    bool split;

    movemobj = mobj;

    mobj->info.xvel = CLAMP(mobj->info.xvel, -30 * 35, 30 * 35);
    mobj->info.yvel = CLAMP(mobj->info.yvel, -30 * 35, 30 * 35);

    remx = mobj->info.xvel * ft;
    remy = mobj->info.yvel * ft;
    do
    {
        if(remx / ft > 15 * 35 || remy / ft > 15 * 35)
        {
            remx *= 0.5;
            remy *= 0.5;
            tryx = mobj->info.x + remx;
            tryy = mobj->info.y + remy;
            split = true;
        }
        else
        {
            tryx = mobj->info.x + remx;
            tryy = mobj->info.y + remy;
            remx = remy = 0;
            split = false;
        }

        if(move_validpos(mobj, tryx, tryy))
        {
            level_unplacemobj(mobj);
            mobj->info.x = tryx;
            mobj->info.y = tryy;
            level_placemobj(mobj);
        }
        else
        {
            if(mobj->player)
                move_slide(mobj, ft);
            else
            {
                mobj->info.xvel = mobj->info.yvel = 0;
                if(mobj->info.flags & MF_MISSILE)
                    move_explodemissile();
                break;
            }
        }
    } while(split);

    level_mobjheights(mobj);
    if(mobj->info.z + (mobj->info.zvel - move_gravity * ft) * ft <= mobjfloorheight)
    {
        framefric = powf(0.90625, 35.0f * ft);
        mobj->info.xvel *= framefric;
        mobj->info.yvel *= framefric;
    }
    else if(mobj->player)
    {
        framefric = powf(0.90625, 35.0f * ft * move_aircontrol);
        mobj->info.xvel *= framefric;
        mobj->info.yvel *= framefric;
    }
}

void move_z(object_t* mobj, float ft)
{
    movemobj = mobj;

    level_mobjheights(mobj);

    // smooth step up
    if(mobj->player && mobj->info.z < mobjfloorheight)
    {
        pviewheight -= mobjfloorheight - mobj->info.z;
        deltaviewheight = (VIEWHEIGHT - pviewheight) / 8.0;
    }

    if(!(mobj->info.flags & MF_NOGRAVITY))
        mobj->info.zvel -= move_gravity * ft;
    
    mobj->info.z += mobj->info.zvel * ft;
    
    if(mobj->info.z <= mobjfloorheight)
    {
        if(mobj->info.flags & MF_MISSILE)
            move_explodemissile();

        if(mobj->player
        && mobj->info.zvel < -move_gravity * 8.0 / 35.0)
            deltaviewheight = mobj->info.zvel / 35.0 / 8.0;

        mobj->info.z = mobjfloorheight;
        mobj->info.zvel = 0;
    }
    else if(mobj->info.z + mobj->info.height >= mobjceilheight)
    {
        if(mobj->info.flags & MF_MISSILE)
            move_explodemissile();
        mobj->info.z = mobjceilheight - mobj->info.height;
        mobj->info.zvel = 0;
    }
}