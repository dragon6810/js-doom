#ifndef _INPUT_H
#define _INPUT_H

#include <stdbool.h>

#include <SDL.h>

#include "player.h"

#define TYPECHAR_UP    1
#define TYPECHAR_DOWN  2
#define TYPECHAR_LEFT  3
#define TYPECHAR_RIGHT 4
#define TYPECHAR_ESC   5

#define KEY_MOUSE1 SDL_NUM_SCANCODES
#define KEY_MOUSE2 (SDL_NUM_SCANCODES + 1)
#define KEY_MOUSE3 (SDL_NUM_SCANCODES + 2)
#define NUM_KEYS (SDL_NUM_SCANCODES + 3)

typedef int input_button_e;

extern char input_typechar;
extern bool input_buttonsdown[NUM_KEYS];
extern input_button_e input_lastbutton;

extern float input_forward;
extern float input_back;
extern float input_left;
extern float input_right;
extern float input_fire;
extern float input_sprint;
extern float input_turnl;
extern float input_turnr;

void input_init(void);
void input_poll(void);
void input_consume(void);
bool input_bind(input_button_e action, const char* cmd);
bool input_unbind(input_button_e action);
void input_runbinds(void);
void input_releaseall(void);
playercmd_t input_buildcmd(float ft);
input_button_e input_findbind(const char* cmd);
void input_rebind(input_button_e key, const char* cmd);
void input_unbindall(void);
void input_writebinds(char* buf, int size);

input_button_e input_findbtn(const char* name);
const char* input_getbtnname(input_button_e btn);

void input_bindcmd(int argc, char** argv);
void input_unbindcmd(int argc, char** argv);
void input_usecmd(int argc, char** argv);
void input_switchwpncmd(int argc, char** argv);

#endif