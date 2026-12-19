#ifndef _LINEATK_H
#define _LINEATK_H

#include "level.h"

extern object_t *lineatkobj;
extern bool isbfg;

float lineatk_findslope(object_t* mobj, angle_t ang, float range);
float lineatk_bulletslope(object_t* mobj);
bool lineatk(int dmg, object_t* mobj, angle_t ang, float dist, float slope);

#endif