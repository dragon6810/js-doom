#ifndef _ROUND_H
#define _ROUND_H

#include "level.h"

#define ROUND_LEN (5*60*TICRATE)
#define INTERMISSION_LEN (10*TICRATE)

typedef enum
{
    PHASE_PLAYING=0,
    PHASE_INTERMISSION
} roundphase_e;

extern roundphase_e roundphase;
extern int roundtics;

#endif