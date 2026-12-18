#include "light.h"

#include <stdlib.h>

#include "rand.h"
#include "think.h"

typedef struct
{
    thinker_t thinker;
    sector_t *sec;
    int type;
    int minlight;
    int maxlight;
    float time;
    int direction; // for glowing
    float light; // for glowing
} lightthink_t;

static bool light_think(thinker_t* thinker, float ft, float progtime)
{
    lightthink_t *think;

    think = (lightthink_t*) thinker;
    if(!think->sec)
        return true;

    switch(think->type)
    {
    case 1:
        think->time -= ft;
        if(think->time > 0)
            break;
        if(think->sec->light == think->maxlight)
        {
            think->sec->light = think->minlight;
            think->time = (float) ((mrand() & 7) + 1) / 35.0;
        }
        else
        {
            think->sec->light = think->maxlight;
            think->time = (float) ((mrand() & 64) + 1) / 35.0;
        }
        break;
    case 2:
    case 3:
    case 4:
    case 12:
    case 13:
        think->time -= ft;
        if(think->time > 0)
            break;
        if(think->sec->light == think->maxlight)
        {
            think->sec->light = think->minlight;
            think->time = ((think->type == 3 || think->type == 12) ? 35.0 : 15.0) / 35.0;
        }
        else
        {
            think->sec->light = think->maxlight;
            think->time = 5.0 / 35.0;
        }
        break;
    case 8:
        if(think->direction == 1)
        {
            think->light += 8.0 * ft * 35.0;
            if(think->light >= think->maxlight)
            {
                think->light = think->maxlight;
                think->direction = -1;
            }
        }
        else if(think->direction == -1)
        {
            think->light -= 8.0 * ft * 35.0;
            if(think->light <= think->minlight)
            {
                think->light = think->minlight;
                think->direction = 1;
            }
        }
        think->sec->light = think->light;
        break;
    default:
        break;
    }
    return false;
}

static bool light_freethink(thinker_t* thinker)
{
    return true;
}

void light_sector(sector_t* sec)
{
    int i;

    lightthink_t *thinker;

    if(!sec)
        return;

    switch(sec->special)
    {
    case 1:
    case 2:
    case 3:
    case 4:
    case 8:
    case 12:
    case 13:
        break;
    default:
        return;
    }

    thinker = calloc(1, sizeof(lightthink_t));
    thinker->thinker.func = light_think;
    thinker->thinker.freefunc = light_freethink;
    thinker->sec = sec;
    thinker->type = sec->special;

    thinker->maxlight = sec->light;
    thinker->minlight = thinker->maxlight;
    for(i=0; i<sec->nlines; i++)
    {
        if(sec->lines[i]->front && sec->lines[i]->front->sector)
            thinker->minlight = MIN(thinker->minlight, sec->lines[i]->front->sector->light);
        if(sec->lines[i]->back && sec->lines[i]->back->sector)
            thinker->minlight = MIN(thinker->minlight, sec->lines[i]->back->sector->light);
    }

    switch(sec->special)
    {
    case 1:
        thinker->time = (float) ((mrand() & 64) + 1) / 35.0;
        break;
    case 2:
    case 3:
    case 4:
    case 12:
    case 13:
        if(thinker->minlight == thinker->maxlight)
            thinker->minlight = 0;
        thinker->time = (sec->special == 12 || sec->special == 13) ? 1.0 / 35.0 : (float) ((mrand() & 7) + 1) / 35.0;
        break;
    case 8:
        thinker->direction = -1;
        thinker->light = thinker->maxlight;
        break;
    default:
        break;
    }

    switch(sec->special)
    {
    case 4:
        sec->special = 16;
        break;
    default:
        sec->special = 0;
        break;
    }

    addthinker(thinker);
}

void light_unload(void)
{
    thinker_t *thinker, *next;

    for(thinker=thinkers; thinker; thinker=next)
    {
        next = thinker->next;
        if(thinker->func == light_think)
            freethinker(thinker);
    }
}
