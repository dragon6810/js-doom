#ifndef _MENU_H
#define _MENU_H

#include "wad.h"

typedef enum
{
    ALIGN_LEFT=0,
    ALIGN_CENTER,
    ALIGN_RIGHT,
} align_e;

typedef enum
{
    MENUEL_BUTTON,
    MENUEL_TEXTBOX,
    MENUEL_TEXT,

    NUM_MENUEL
} menuel_e;

typedef struct
{
    lumpinfo_t *lump; // if NULL, use text instead
    const char *text;

    void (*callback)(void);
} menuel_button_t;

typedef struct
{
    int max;
    char *text; // should be at least max + 1
    int cursor;
} menuel_textbox_t;

typedef struct
{
    char *text;
    int width; // wrapping
} menuel_text_t;

typedef struct
{
    int x;
    int y; // centered

    align_e xalign;

    menuel_e type;
    union
    {
        menuel_button_t button;
        menuel_textbox_t textbox;
        menuel_text_t text;
    };
} menuel_t;

typedef struct
{
    int nels;
    menuel_t *els;

    int selection;
    float timeofselection;
} menu_t;

extern lumpinfo_t *textlumps[256];

void menu_init(void);
void menu_draw(menu_t* menu, float time);
void menu_drawtext(int x, int y, const char* text, bool monospace);
int menu_gettextwidth(const char* text);
void menu_input(menu_t* menu, float time, bool select, bool press, bool left, bool right, bool backspace);

#endif