#include "console.h"

#include <string.h>

#include <emscripten.h>

#include "command.h"
#include "doommath.h"
#include "draw.h"
#include "input.h"
#include "screen.h"
#include "textinput.h"

#define CONSOLE_BG "FLOOR4_8"
#define CONSOLE_NLINES 10
#define CONSOLE_LINEHEIGHT 8
#define CONSOLE_LOGSIZE 128
#define CONSOLE_HEIGHT ((CONSOLE_NLINES + 1) * CONSOLE_LINEHEIGHT + 1)
#define CONSOLE_DROPSPEED 192 // pixels per second
#define CONSOLE_CMDINPUTSIZE 48
#define CONSOLE_CHARWIDTH ((320-1) / 8)
#define CONSOLE_MAXHISTORY 64

static fixed_t dropdown = 0;
static int dropdowndir = 0;
static char cmdinputtext[CONSOLE_CMDINPUTSIZE + 1] = {};
static textinput_t cmdinput = { .text = cmdinputtext, .max = CONSOLE_CMDINPUTSIZE, 
                                .width = CONSOLE_CHARWIDTH-1, .cursor = 0, .scroll = 0};
// rotating buffer thing
static char cmdlog[CONSOLE_LOGSIZE][CONSOLE_CHARWIDTH + 1] = {};
static int cmdlogcount = 0;
static int cmdloghead = 0;
static int cmdlogscroll = 0; // lines up from bottom
// also rotating bugger
static char history[CONSOLE_MAXHISTORY][CONSOLE_CMDINPUTSIZE + 1] = {};
static int historyhead = 0;
static int historyselection = -1; // -1 means youre just typing in a new cmd
static char cmdcache[CONSOLE_CMDINPUTSIZE + 1] = {}; // stash your current input when your flipping through history

bool console_isopen(void)
{
    return dropdown || dropdowndir;
}

void console_open(void)
{
    if(dropdown == CONSOLE_HEIGHT << FIXEDSHIFT)
        return;
    
    dropdowndir = 1;
}

static void console_scrolllog(int dir)
{
    int max;

    max = cmdlogcount > CONSOLE_NLINES ? cmdlogcount - CONSOLE_NLINES : 0;
    cmdlogscroll = CLAMP(cmdlogscroll + dir, 0, max);
}

EM_JS_DEPS(console, "$stringToUTF8OnStack,$stackSave,$stackRestore");

EMSCRIPTEN_KEEPALIVE
void console_print(const char* text)
{
    do
    {
        strncpy(cmdlog[cmdloghead], text, CONSOLE_CHARWIDTH);
        cmdlog[cmdloghead][CONSOLE_CHARWIDTH] = 0;
        text += strlen(cmdlog[cmdloghead]);
        cmdloghead = (cmdloghead + 1) % CONSOLE_LOGSIZE;
        if(cmdlogcount < CONSOLE_LOGSIZE)
            cmdlogcount++;
        if(cmdlogscroll)
            console_scrolllog(1);
    } while(*text);
}

static void console_submit(void)
{
    printf(">%s\n", cmdinput.text);

    command_parse(cmdinput.text, 0);

    strncpy(history[historyhead], cmdinput.text, CONSOLE_CMDINPUTSIZE + 1);
    historyhead = (historyhead + 1) % CONSOLE_MAXHISTORY;

    textinput_reset(&cmdinput);

    historyselection = -1;
}

void console_input(void)
{
    if(input_typechar == '`')
    {
        input_consume();
        console_open();
        input_releaseall();
        return;
    }

    if(!console_isopen())
        return;
    
    if(input_typechar == TYPECHAR_ESC)
    {
        input_consume();
        dropdowndir = -1;
        return;
    }

    if(dropdown != CONSOLE_HEIGHT << FIXEDSHIFT)
    {
        input_consume();
        return;
    }

    if(input_typechar == '\n')
    {
        input_consume();
        if(cmdinput.text[0])
            console_submit();
        return;
    }

    if(input_typechar == TYPECHAR_UP && !input_buttonsdown[SDL_SCANCODE_LSHIFT])
    {
        input_consume();
        if(historyselection == -1)
        {
            if(!history[(historyhead-1+CONSOLE_MAXHISTORY)%CONSOLE_MAXHISTORY][0])
                return;
            strncpy(cmdcache, cmdinput.text, CONSOLE_CMDINPUTSIZE + 1);
            historyselection = (historyhead-1+CONSOLE_MAXHISTORY)%CONSOLE_MAXHISTORY;
            strncpy(cmdinput.text, history[historyselection], CONSOLE_CMDINPUTSIZE + 1);
            textinput_toend(&cmdinput);
            return;
        }

        historyselection--;
        if(historyselection == historyhead - 1 || !history[(historyselection+CONSOLE_MAXHISTORY)%CONSOLE_MAXHISTORY][0])
        {
            historyselection++;
            return;
        }

        historyselection = (historyselection + CONSOLE_MAXHISTORY) % CONSOLE_MAXHISTORY;
        strncpy(cmdinput.text, history[historyselection], CONSOLE_CMDINPUTSIZE + 1);
        textinput_toend(&cmdinput);

        return;
    }
    if(input_typechar == TYPECHAR_DOWN && !input_buttonsdown[SDL_SCANCODE_LSHIFT])
    {
        input_consume();
        if(historyselection == -1)
            return;
        
        if(historyselection == (historyhead-1+CONSOLE_MAXHISTORY)%CONSOLE_MAXHISTORY)
        {
            strncpy(cmdinput.text, cmdcache, CONSOLE_CMDINPUTSIZE + 1);
            textinput_toend(&cmdinput);
            historyselection = -1;
            return;
        }

        historyselection++;
        historyselection = (historyselection + CONSOLE_MAXHISTORY) % CONSOLE_MAXHISTORY;
        strncpy(cmdinput.text, history[historyselection], CONSOLE_CMDINPUTSIZE + 1);
        textinput_toend(&cmdinput);

        return;   
    }

    if(input_typechar == TYPECHAR_UP && input_buttonsdown[SDL_SCANCODE_LSHIFT])
    {
        console_scrolllog(1);
        input_consume();
    }
    if(input_typechar == TYPECHAR_DOWN && input_buttonsdown[SDL_SCANCODE_LSHIFT])
    {
        console_scrolllog(-1);
        input_consume();
    }
    
    textinput_input(&cmdinput);
    input_consume();
}

static void console_drawbg(void)
{
    lumpinfo_t *lump;
    fixed_t scale, iscale;
    int x, y, truedrop;
    fixed_t s, t;
    int is, it;

    lump = wad_findlump(CONSOLE_BG, true);
    if(!lump)
        return;

    scale = fixeddiv(screenheight << FIXEDSHIFT, 200 << FIXEDSHIFT);
    iscale = fixeddiv(200 << FIXEDSHIFT, screenheight << FIXEDSHIFT);
    truedrop = fixedmul(dropdown, scale) >> FIXEDSHIFT;

    for(y=0, t=-dropdown; y<truedrop&&y<drawscreen->h; y++, t+=iscale)
    {
        it = (t >> FIXEDSHIFT) & 63;
        for(x=0, s=0; x<drawscreen->w; x++, s+=iscale)
        {
            is = (s >> FIXEDSHIFT) & 63;
            drawscreen->pixels[y * drawscreen->w + x] = ((uint8_t*)lump->cache)[it * 64 + is];
        }
    }
}

void console_draw(void)
{
    int i;

    int linenum;

    if(!dropdown)
        return;

    console_drawbg();
    draw_darkrect(0, dropdown >> FIXEDSHIFT, 320, (dropdown >> FIXEDSHIFT) + 1, colormap->maps[24]);
    draw_darkrect(0, (dropdown >> FIXEDSHIFT) + 1, 320, (dropdown >> FIXEDSHIFT) + 2, colormap->maps[14]);

    for(i=0; i<CONSOLE_NLINES; i++)
    {
        linenum = (cmdloghead - CONSOLE_NLINES - cmdlogscroll + i + CONSOLE_LOGSIZE) % CONSOLE_LOGSIZE;
        draw_drawtext(1, (dropdown >> FIXEDSHIFT) - CONSOLE_HEIGHT + 1 + i * CONSOLE_LINEHEIGHT, cmdlog[linenum], true);
    }

    draw_drawtext(1, (dropdown >> FIXEDSHIFT) - CONSOLE_LINEHEIGHT, "]", true);
    textinput_draw(&cmdinput, 9, (dropdown >> FIXEDSHIFT) - CONSOLE_LINEHEIGHT, true);
}

void console_tick(float ft)
{
    if(dropdowndir != -1 && dropdowndir != 1)
        return;
    dropdown += dropdowndir * fixedmul(CONSOLE_DROPSPEED << FIXEDSHIFT, FLOATTOFIXED(ft));
    if(dropdowndir == 1 && dropdown > CONSOLE_HEIGHT << FIXEDSHIFT)
    {
        dropdown = CONSOLE_HEIGHT << FIXEDSHIFT;
        dropdowndir = 0;
    }
    if(dropdowndir == -1 && dropdown < 0)
    {
        dropdown = 0;
        dropdowndir = 0;
    }
}