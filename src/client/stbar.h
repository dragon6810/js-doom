#ifndef _STBAR_H
#define _STBAR_H

#include <stdbool.h>

extern bool stbar_justreset;
extern int stbar_damagedir;
extern bool stbar_gotdamage;

// call on wad load or screen resize
void stbar_init(void);
void stbar_makethink(void);
void stbar_draw(void);

#endif