#ifndef _RIPPLE_H
#define _RIPPLE_H

#include "wad.h"

#define NLIQUIDFRAMES 4

typedef struct
{
    int cur;
    int h[2][FLAT_RES*FLAT_RES];
    int nframes;
    lumpinfo_t *flats[NLIQUIDFRAMES];
    uint8_t data[FLAT_RES*FLAT_RES];
    float tictime;
} ripple_t;

typedef enum
{
    RIPPLE_NUK=0,
    RIPPLE_BLOOD,
    RIPPLE_LAVA,
    RIPPLE_WATER,

    NRIPPLE
} ripple_e;

extern ripple_t ripples[NRIPPLE];

void ripple_init(void);
void ripple_step(float ft);

#endif