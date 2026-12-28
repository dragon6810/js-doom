#include "console.h"

#include <string.h>

#include "doommath.h"
#include "draw.h"
#include "input.h"
#include "screen.h"
#include "textinput.h"

#define CONSOLE_BG "FLOOR4_8"
#define CONSOLE_NLINES 10
#define CONSOLE_LINEHEIGHT 8
#define CONSOLE_HEIGHT ((CONSOLE_NLINES + 1) * CONSOLE_LINEHEIGHT + 1)
#define CONSOLE_DROPSPEED 192 // pixels per second
#define CONSOLE_CMDINPUTSIZE 48
#define CONSOLE_CHARWIDTH ((320-1) / 8)

static fixed_t dropdown = 0;
static int dropdowndir = 0;
static char cmdinputtext[CONSOLE_CMDINPUTSIZE + 1] = {};
static textinput_t cmdinput = { .text = cmdinputtext, .max = CONSOLE_CMDINPUTSIZE, 
                                .width = CONSOLE_CHARWIDTH-1, .cursor = 0, .scroll = 0};
// rotating buffer thing
static char cmdlog[CONSOLE_NLINES][CONSOLE_CHARWIDTH + 1] = {};
static int cmdloghead = 0;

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

static void console_submit(void)
{
    strncpy(cmdlog[cmdloghead] + 1, cmdinput.text, CONSOLE_CHARWIDTH - 1);
    cmdlog[cmdloghead][0] = '>';
    cmdlog[cmdloghead][CONSOLE_CHARWIDTH] = 0;
    cmdloghead = (cmdloghead + 1) % CONSOLE_NLINES;
    textinput_reset(&cmdinput);
}

void console_input(void)
{
    if(input_typechar == '`')
    {
        console_open();
        return;
    }

    if(!console_isopen())
        return;
    
    if(input_typechar == TYPECHAR_ESC)
    {
        dropdowndir = -1;
        return;
    }

    if(dropdown != CONSOLE_HEIGHT << FIXEDSHIFT)
        return;

    if(input_typechar == '\n')
    {
        input_typechar = 0;
        console_submit();
        return;
    }
    
    textinput_input(&cmdinput);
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

    for(i=0; i<CONSOLE_NLINES; i++)
    {
        linenum = (cmdloghead + i) % CONSOLE_NLINES;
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