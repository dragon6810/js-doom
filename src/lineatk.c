#include "lineatk.h"

#include <string.h>

#include "rand.h"
#include "special.h"
#include "wad.h"

#define MELEERANGE 64

float linez;
float atkx1, atky1, atkx2, atky2;
float topslope, botslope;
float lineslope;
float aimdst;
object_t *atkmobj;
bool dealtdamage;
int linedmg;
object_t *lineatkobj = NULL;

bool isbfg = false;

static bool aimlinecol(float x1, float y1, float x2, float y2, linedef_t* line, float t)
{
    float dist, bottom, top, lbotslope, ltopslope;

    dist = t * aimdst;

    if(!line->back || !line->back->sector)
        return true;

    bottom = level_linelower(line) - linez;
    top = level_lineupper(line) - linez;

    if(bottom >= top)
        return true;

    lbotslope = bottom / dist;
    ltopslope = top / dist;

    topslope = MIN(topslope, ltopslope);
    botslope = MAX(botslope, lbotslope);

    if(botslope >= topslope)
        return true;

    return false;
}

static bool aimmobjcol(float x1, float y1, float x2, float y2, object_t* mobj, float t)
{
    float dist;
    float mobjtop, mobjbottom, mtopslope, mbotslope;

    if(mobj == atkmobj)
        return false;

    if(~mobj->info.flags & MF_SHOOTABLE)
        return false;

    dist = aimdst * t;

    mobjbottom = mobj->info.z - linez;
    mobjtop = mobjbottom + mobjinfo[mobj->info.type].height;

    mbotslope = mobjbottom / dist;
    mtopslope = mobjtop / dist;

    if(mbotslope >= mtopslope)
        return false;

    if(mbotslope >= topslope)
        return false;

    if(mtopslope <= botslope)
        return false;

    mtopslope = MIN(mtopslope, topslope);
    mbotslope = MAX(mbotslope, botslope);

    lineslope = LERP(mbotslope, mtopslope, 0.5);
    lineatkobj = mobj;

    return true;
}

float lineatk_findslope(object_t* mobj, angle_t ang, float range)
{
    float x1, x2, y1, y2;
    float cosang, sinang;

    atkmobj = mobj;

    cosang = ANGCOS(ang);
    sinang = ANGSIN(ang);

    aimdst = range;

    x1 = mobj->info.x;
    y1 = mobj->info.y;
    x2 = x1 + cosang * aimdst;
    y2 = y1 + sinang * aimdst;

    linez = mobj->info.z + (mobjinfo[mobj->info.type].height / 2.0) + 8;
    topslope = 0.625;
    botslope = -0.625;
    lineslope = 0;

    lineatkobj = NULL;
    level_traverseline(x1, y1, x2, y2, false, aimlinecol, aimmobjcol);

    return lineslope;
}

float lineatk_bulletslope(object_t* mobj)
{
    float slope;

    slope = lineatk_findslope(mobj, mobj->info.angle, 1024);
    if(!lineatkobj)
        slope = lineatk_findslope(mobj, mobj->info.angle + (1 << 26), 1024);
    if(!lineatkobj)
        slope = lineatk_findslope(mobj, mobj->info.angle - (1 << 26), 1024);

    return slope;
}

static void spawnhitfx(mobjtype_t type, statenum_t state, float t, float backoff)
{
    int edict;
    object_t *mobj;
    float frac;

    edict = level_findnewedict();
    if(edict < 0)
        return;
    mobj = &mobjs[edict];

    frac = t - backoff / aimdst;

    memset(mobj, 0, sizeof(object_t));
    mobj->info.exists = true;
    mobj->info.type = type;
    mobj->info.x = LERP(atkx1, atkx2, frac);
    mobj->info.y = LERP(atky1, atky2, frac);
    mobj->info.z = linez + lineslope * frac * aimdst + (prand() - prand()) / 64.0;
    mobj->info.attacker = -1;
    mobj->info.health = mobjinfo[type].spawnhealth;
    mobj->info.flags = mobjinfo[type].flags;
    mobj->info.height = mobjinfo[type].height;
    mobj->info.state = state;
    mobj->info.zvel = (type == MT_BLOOD ? 2 : 1) * 35.0;

    level_placemobj(mobj);
    level_addmobjthinker(mobj);
}

static void spawnpuff(float t, float backoff)
{
    spawnhitfx(MT_PUFF, aimdst <= MELEERANGE ? S_PUFF3 : mobjinfo[MT_PUFF].spawnstate, t, backoff);
}

static bool atklinecol(float x1, float y1, float x2, float y2, linedef_t* line, float t)
{
    int i;

    float dist, bottom, top, lbotslope, ltopslope, z;

    dist = t * aimdst;

    bottom = level_linelower(line) - linez;
    top = level_lineupper(line) - linez;

    lbotslope = bottom / dist;
    ltopslope = top / dist;

    if(!line->back || !line->back->sector
    || bottom >= top
    || lbotslope >= lineslope
    || ltopslope <= lineslope)
    {
        switch(line->special)
        {
        case 46:
            if(line->back && line->back->sector)
                special_applydoorspecial(atkmobj, line->back->sector, line->special);
            break;
        case 24:
        case 47:
            for(i=0; i<nsectors; i++)
                if(sectors[i].tag == line->tag)
                    special_applyfloorspecial(atkmobj, &sectors[i], line->special, line->front ? line->front->sector : NULL);
            line->special = 0;
            break;
        }

        // no puff on sky
        z = linez + lineslope * dist;
        if(line->front && line->front->sector && line->front->sector->ceiltex == skylump)
        {
            if(z > line->front->sector->ceilheight)
                return true;
            if(line->back && line->back->sector && line->back->sector->ceiltex == skylump)
                return true;
        }

        spawnpuff(t, 4);
        return true;
    }

    return false;
}

static bool atkmobjcol(float x1, float y1, float x2, float y2, object_t* mobj, float t)
{
    float dist;
    float mobjtop, mobjbottom, mtopslope, mbotslope;

    if(mobj == atkmobj)
        return false;

    if(!(mobj->info.flags & MF_SHOOTABLE))
        return false;

    dist = aimdst * t;

    mobjbottom = mobj->info.z - linez;
    mobjtop = mobjbottom + mobjinfo[mobj->info.type].height;

    mbotslope = mobjbottom / dist;
    mtopslope = mobjtop / dist;

    if(mbotslope >= mtopslope)
        return false;

    if(mbotslope > lineslope)
        return false;

    if(mtopslope < lineslope)
        return false;

    if(!isbfg)
    {
        if(mobj->info.flags & MF_NOBLOOD)
            spawnpuff(t, 10);
        else if(linedmg < 9)
            spawnhitfx(MT_BLOOD, S_BLOOD3, t, 10);
        else if(linedmg <= 12)
            spawnhitfx(MT_BLOOD, S_BLOOD2, t, 10);
        else
            spawnhitfx(MT_BLOOD, mobjinfo[MT_BLOOD].spawnstate, t, 10);
    }

    dealtdamage = true;
    level_damagemobj(mobj, linedmg, atkmobj, atkmobj);
    lineatkobj = mobj;
    return true;
}

bool lineatk(int dmg, object_t* mobj, angle_t ang, float dist, float slope)
{
    float x1, x2, y1, y2;
    float cosang, sinang;

    atkmobj = mobj;
    linedmg = dmg;

    cosang = ANGCOS(ang);
    sinang = ANGSIN(ang);

    aimdst = dist;

    x1 = mobj->info.x;
    y1 = mobj->info.y;
    x2 = x1 + cosang * aimdst;
    y2 = y1 + sinang * aimdst;
    atkx1 = x1;
    atky1 = y1;
    atkx2 = x2;
    atky2 = y2;

    linez = mobj->info.z + (mobjinfo[mobj->info.type].height / 2.0) + 8;
    lineslope = slope;

    dealtdamage = false;
    lineatkobj = NULL;
    level_traverseline(x1, y1, x2, y2, false, atklinecol, atkmobjcol);

    return dealtdamage;
}
