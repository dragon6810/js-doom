#ifndef _MENU_H
#define _MENU_H

#include "draw.h"
#include "textinput.h"
#include "wad.h"

typedef enum
{
    MENUEL_BUTTON,
    MENUEL_TEXTBOX,
    MENUEL_TEXT,
    MENUEL_PIC,
    MENUEL_SLIDER,
    MENUEL_BIND,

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
    char *text;
    int width; // wrapping
} menuel_text_t;

typedef struct
{
    lumpinfo_t *lump;
} menuel_pic_t;

typedef struct
{
    float *value;
    float max;
    void (*onchange)(void); // can be NULL
} menuel_slider_t;

typedef struct
{
    const char* name;
    const char* cmd;
} menuel_bind_t;

typedef struct
{
    int x;
    int y; // centered

    align_e xalign;

    menuel_e type;
    union
    {
        menuel_button_t button;
        textinput_t textbox;
        menuel_text_t text;
        menuel_pic_t pic;
        menuel_slider_t slider;
        menuel_bind_t bind;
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

    struct menu_s *prev;
    struct menu_s *next;

    const char* name; // can be NULL

    menuel_t *bindel;
} menu_t;

extern menu_t *curmenu;

void menu_init(void);
void menu_draw(menu_t* menu, float time);
void menu_input(menu_t* menu, float time);

#endif