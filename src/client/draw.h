#ifndef _DRAW_H
#define _DRAW_H

#include "doommath.h"
#include "level.h"
#include "screen.h"
#include "tex.h"
#include "wad.h"

#define TEXTHEIGHT 7
#define LINEHEIGHT (TEXTHEIGHT + 2)

extern uint8_t transtbls[NUM_MC][256];
extern screen_t *drawscreen;
extern bool dofuzz;

extern lumpinfo_t *textlumps[256];

typedef enum
{
    ALIGN_LEFT=0,
    ALIGN_CENTER,
    ALIGN_RIGHT,
} align_e;

void draw_init(void);
// trans can be NULL
void draw_rect(uint8_t col, int x, int y, int w, int h);
void draw_scaledpic(pic_t* pic, uint8_t* trans, uint8_t* colmap, fixed_t x, fixed_t y);
void draw_postcolumn(post_t* post, uint8_t* map, int x, int y1, int y2, fixed_t texmid, fixed_t iscale, fixed_t scale);
void draw_transpostcolumn(post_t* post, uint8_t* trans, uint8_t* map, int x, int y1, int y2, fixed_t texmid, fixed_t iscale, fixed_t scale);
void draw_texcolumn(uint8_t* col, uint8_t* map, int x, int y1, int y2, fixed_t texmid, fixed_t iscale, fixed_t scale);
void draw_invertrect(int x1, int y1, int x2, int y2);
void draw_darkrect(int x1, int y1, int x2, int y2, uint8_t* map);
int draw_getcharwidth(char c);
void draw_drawtextn(int x, int y, const char* text, int len, bool monospace);
void draw_drawtext(int x, int y, const char* text, bool monospace);
void draw_drawwrapped(char *text, align_e align, int xanchor, int width, int top);
int draw_gettextwidth(const char* text);
int draw_nlines(const char* text, int width);
bool draw_candrawchar(char c);

#endif