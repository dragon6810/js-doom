#ifndef _DRAW_H
#define _DRAW_H

#include "doommath.h"
#include "level.h"
#include "screen.h"
#include "tex.h"
#include "wad.h"

extern uint8_t transtbls[NUM_MC][256];
extern screen_t *drawscreen;
extern bool dofuzz;

void draw_init(void);
// trans can be NULL
void draw_rect(uint8_t col, int x, int y, int w, int h);
void draw_scaledpic(pic_t* pic, uint8_t* trans, uint8_t* colmap, fixed_t x, fixed_t y);
void draw_postcolumn(post_t* post, uint8_t* map, int x, int y1, int y2, fixed_t texmid, fixed_t iscale, fixed_t scale);
void draw_transpostcolumn(post_t* post, uint8_t* trans, uint8_t* map, int x, int y1, int y2, fixed_t texmid, fixed_t iscale, fixed_t scale);
void draw_texcolumn(uint8_t* col, uint8_t* map, int x, int y1, int y2, fixed_t texmid, fixed_t iscale, fixed_t scale);
void draw_invertrect(int x1, int y1, int x2, int y2);

#endif