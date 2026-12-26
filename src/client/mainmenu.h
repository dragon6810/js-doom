#ifndef _MAINMENU_H
#define _MAINMENU_H

#include <stdbool.h>

void mainmenu_findlumps(void);
// call before menu_draw
void mainmenu_draw(void);
void mainmenu_init(void);
void mainmenu_open(void);
void mainmenu_failconn(void);

#endif