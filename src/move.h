#ifndef _MOVE_H
#define _MOVE_H

#include "level.h"

extern float move_gravity;
extern float move_aircontrol;

bool move_validpos(object_t* mobj, float x, float y);
void move(object_t* mobj, float ft);
void move_xy(object_t* mobj, float ft);
void move_z(object_t* mobj, float ft);

#endif