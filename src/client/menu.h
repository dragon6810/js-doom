#ifndef _MENU_H
#define _MENU_H

#include "draw.h"
#include "wad.h"

typedef enum
{
    MENUEL_BUTTON,
    MENUEL_TEXTBOX,
    MENUEL_TEXT,
    MENUEL_PIC,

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
    lumpinfo_t *lump;
} menuel_pic_t;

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
        menuel_pic_t pic;
    };
} menuel_t;

typedef struct menu_s
{
    int nels;
    menuel_t *els;

    struct menu_s *parent;
    bool lockescape;
    bool darken;

    int selection;
    float timeofselection;
} menu_t;

extern menu_t *curmenu;

void menu_init(void);
void menu_draw(menu_t* menu, float time);
void menu_input(menu_t* menu, float time);

#endif