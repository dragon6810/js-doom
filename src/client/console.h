#ifndef _CONSOLE_H
#define _CONSOLE_H

#include <stdbool.h>

bool console_isopen(void);
void console_open(void);
void console_print(const char* text);
void console_input(void);
void console_draw(void);
void console_tick(float ft);

#endif