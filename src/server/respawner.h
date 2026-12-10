#ifndef _RESPAWNER_H
#define _RESPAWNER_H

#include "info.h"
#include "doommath.h"

#define MAX_RESPAWNER 128

typedef struct
{
    int tics; // -1 = not active
    mobjtype_t type;
    float x, y;
    angle_t angle;
    int spawnflags;
} respawner_t;

extern respawner_t respawners[MAX_RESPAWNER];

void respawner_clear(void);

#endif