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

static const char *liquidnames[NRIPPLE] = { "NUKAGE", "BLOOD", "LAVA", "FWATER" };

void ripple_init(void)
{
    int i, j;

    char name[9];

    for(i=0; i<NRIPPLE; i++)
    {
        ripples[i].cur = 0;
        memset(ripples[i].h[0], 0, sizeof(ripples[i].h[0]));
        memset(ripples[i].h[1], 0, sizeof(ripples[i].h[1]));
        memset(ripples[i].data, 0, sizeof(ripples[i].data));
        ripples[i].tictime = 0;

        memset(ripples[i].flats, 0, sizeof(ripples[i].flats));
        for(j=0; j<NLIQUIDFRAMES; j++)
        {
            snprintf(name, sizeof(name), "%s%d", liquidnames[i], j + 1);
            if(!(ripples[i].flats[j] = wad_findlump(name, true)))
                break;
        }
        ripples[i].nframes = j;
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
    uint8_t *flat;

    if(!ripple->nframes)
        return;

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

    wad_cache(ripple->flats[curframe % ripple->nframes]);
    flat = ripple->flats[curframe % ripple->nframes]->cache;
    for(y=0; y<FLAT_RES; y++)
    {
        for(x=0; x<FLAT_RES; x++)
        {
            i = y * FLAT_RES + x;
            v = CLAMP(ripple->h[ripple->cur][i] / (1 << WARPSHIFT), -WARPMAX, WARPMAX);
            ripple->data[i] = flat[((y - v) & 63) * FLAT_RES + ((x + v) & 63)];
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

    for(i=0; i<NRIPPLE; i++)
        ripple_stepripple(&ripples[i], ft);
}
