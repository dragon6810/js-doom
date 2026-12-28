#include "textinput.h"

#include <string.h>

#include "draw.h"
#include "input.h"

void textinput_input(textinput_t* text)
{
    int len;
    char *textdata;
    
    textdata = text->text;

    if(input_typechar == TYPECHAR_LEFT)
        text->cursor--;
    if(input_typechar == TYPECHAR_RIGHT)
        text->cursor++;

    len = strlen(textdata);
    if(text->cursor < 0)
        text->cursor = 0;
    if(text->cursor > len)
        text->cursor = len;

    if(input_typechar == '\b' && text->cursor)
    {
        memmove(textdata + text->cursor - 1, textdata + text->cursor, len - text->cursor + 1);
        text->cursor--;
        len--;
    }

    // text holds max + 1 chars
    if(input_typechar >= ' ' && draw_candrawchar(input_typechar) && len < text->max)
    {
        memmove(textdata + text->cursor + 1, textdata + text->cursor, len - text->cursor + 1);
        textdata[text->cursor] = input_typechar;
        text->cursor++;
        len++;
    }

    if(text->cursor < text->scroll)
        text->scroll = text->cursor;
    if(text->cursor - text->scroll > text->width)
        text->scroll = text->cursor - text->width;

    if(text->scroll > len - text->width)
        text->scroll = len - text->width;
    if(text->scroll < 0)
        text->scroll = 0;

    input_typechar = 0;
}

void textinput_draw(textinput_t* text, int x, int y, bool showcursor)
{
    draw_drawtextn(x, y, text->text + text->scroll, MIN(text->width, strlen(text->text) - text->scroll), true);
    if(!showcursor)
        return;

    draw_invertrect(x + (text->cursor - text->scroll) * 8, y, x + (text->cursor - text->scroll) * 8 + 8, y + 7);
}

void textinput_reset(textinput_t* text)
{
    text->text[0] = 0;
    text->cursor = text->scroll = 0;
}

void textinput_toend(textinput_t* text)
{
    int len;

    len = strlen(text->text);

    text->cursor = len;
    text->scroll = 0;
    if(text->cursor - text->scroll > text->width)
        text->scroll = text->cursor - text->width;

    if(text->scroll > len - text->width)
        text->scroll = len - text->width;
    if(text->scroll < 0)
        text->scroll = 0;
}