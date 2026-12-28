#ifndef _TEXTINPUT_H
#define _TEXTINPUT_H

#include <stdbool.h>

typedef struct
{
    char *text; // should be at least max + 1
    int max;
    int width; // how many chars wide to display
    int cursor;
    int scroll; // first visible char
} textinput_t;

void textinput_input(textinput_t* text);
void textinput_draw(textinput_t* text, int x, int y, bool showcursor);
void textinput_reset(textinput_t* text);
void textinput_toend(textinput_t* text);

#endif