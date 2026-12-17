#include "ripples.h"

#include <string.h>

#include "doommath.h"
#include "rand.h"

#define RIPPLETIME 0.05
#define DROPCHANCE 32
#define DROPHEIGHT 512
#define DAMPSHIFT 6
#define WARPSHIFT 5
#define WARPMAX 32

ripple_t ripples[NRIPPLE] = {};

static float switchtimer = 0;
static int curframe = 0;

void ripple_init(void)
{
    int i;

    char name[8];

    for(i=0; i<NRIPPLE; i++)
    {
        ripples[i].cur = 0;
        memset(ripples[i].h[0], 0, sizeof(ripples[i].h[0]));
        memset(ripples[i].h[1], 0, sizeof(ripples[i].h[1]));
        memset(ripples[i].data, 0, sizeof(ripples[i].data));
        ripples[i].tictime = 0;
    }

    for(i=0; i<NLIQUIDFRAMES; i++)
    {
        snprintf(name, sizeof(name), "NUKAGE%d", i + 1);
        ripples[RIPPLE_NUK].flats[i] = wad_findlump(name, true);
        snprintf(name, sizeof(name), "BLOOD%d", i + 1);
        ripples[RIPPLE_BLOOD].flats[i] = wad_findlump(name, true);
        snprintf(name, sizeof(name), "LAVA%d", i + 1);
        ripples[RIPPLE_LAVA].flats[i] = wad_findlump(name, true);
        snprintf(name, sizeof(name), "FWATER%d", i + 1);
        ripples[RIPPLE_WATER].flats[i] = wad_findlump(name, true);
    }
}

static void ripple_drop(int* h)
{
    int x, y, dx, dy;

    x = mrand() & 63;
    y = mrand() & 63;
    for(dy=-1; dy<=1; dy++)
        for(dx=-1; dx<=1; dx++)
            h[((y + dy) & 63) * FLAT_RES + ((x + dx) & 63)] += dx || dy ? DROPHEIGHT / 4 : DROPHEIGHT;
}

static void ripple_stepripple(ripple_t* ripple, float ft)
{
    int x, y;

    int i, v;
    int *cur, *old;
    ripple->tictime += ft;

    for(; ripple->tictime >= RIPPLETIME; ripple->tictime -= RIPPLETIME)
    {
        cur = ripple->h[ripple->cur];
        old = ripple->h[!ripple->cur];
        for(y=0; y<FLAT_RES; y++)
        {
            for(x=0; x<FLAT_RES; x++)
            {
                i = y * FLAT_RES + x;
                v = (cur[y * FLAT_RES + ((x + 1) & 63)]
                + cur[y * FLAT_RES + ((x - 1) & 63)]
                + cur[((y + 1) & 63) * FLAT_RES + x]
                + cur[((y - 1) & 63) * FLAT_RES + x]) / 2 - old[i];
                old[i] = v - (v >> DAMPSHIFT);
            }
        }

        ripple->cur = !ripple->cur;

        if(mrand() < DROPCHANCE)
            ripple_drop(ripple->h[ripple->cur]);
    }

    wad_cache(ripple->flats[0]);
    for(y=0; y<FLAT_RES; y++)
    {
        for(x=0; x<FLAT_RES; x++)
        {
            i = y * FLAT_RES + x;
            v = CLAMP(ripple->h[ripple->cur][i] / (1 << WARPSHIFT), -WARPMAX, WARPMAX);
            ripple->data[i] = ((uint8_t*)ripple->flats[curframe]->cache)[((y - v) & 63) * FLAT_RES + ((x + v) & 63)];
        }
    }
}

void ripple_step(float ft)
{
    int i;

    switchtimer += ft;
    while(switchtimer > 8.0 / 35.0)
    {
        switchtimer -= 8.0 / 35.0;
        //curframe++;
    }
    curframe %= NLIQUIDFRAMES;

    for(i=0; i<NRIPPLE; i++)
        ripple_stepripple(&ripples[i], ft);
}
