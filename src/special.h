#ifndef _SPECIAL_H
#define _SPECIAL_H

#include "level.h"

void special_unload(void);
bool special_applydoorspecial(object_t* user, sector_t* sec, int special);
bool special_applyfloorspecial(object_t* user, sector_t* sec, int special, sector_t* frontofline);
bool special_applystairspecial(object_t* user, sector_t* sec, int special);
bool special_applydonutspecial(object_t* user, sector_t* sec, int special);
bool special_applycrushspecial(object_t* user, sector_t* sec, int special);
bool special_applylightspecial(object_t* user, sector_t* sec, int special);
bool special_door(object_t* user, linedef_t* line, int special);
bool special_plat(object_t* user, sector_t* sec, int special);
bool special_switch(object_t* user, linedef_t* line, int special);
bool special_teleport(object_t* user, sector_t* sec, int special, bool frombehind);

#endif