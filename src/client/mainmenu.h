#ifndef _MAINMENU_H
#define _MAINMENU_H

#include <stdbool.h>

void mainmenu_findlumps(void);
void mainmenu_draw(float time, bool select, bool press, bool left, bool right, bool backspace);
void mainmenu_init(void);

#endif