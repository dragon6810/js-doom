#include "mainmenu.h"

#include <stdlib.h>
#include <string.h>

#include <emscripten.h>

#include "client.h"
#include "connection.h"
#include "draw.h"
#include "menu.h"
#include "rand.h"
#include "wad.h"

void mainmenu_mainconncallback(void);
void mainmenu_connconncallback(void);

lumpinfo_t *backgroundlump = NULL;
static menuel_t mainmenuels[] = 
{
    { .x = 160, .y = 100, .xalign = ALIGN_CENTER, .type = MENUEL_BUTTON, .button.lump = NULL, .button.callback = mainmenu_mainconncallback },
    { .x = 160, .y = 120, .xalign = ALIGN_CENTER, .type = MENUEL_BUTTON, .button.lump = NULL, .button.callback = NULL },
};
static menu_t mainmenu = { 2, &mainmenuels, 0 };

static char connaddr[22] = "localhost";
static menuel_t connmenuels[] = 
{
    { .x = 160, .y = 80, .xalign = ALIGN_CENTER, .type = MENUEL_TEXTBOX, .textbox.max = PLAYER_MAXNAME, .textbox.text = player.name },
    { .x = 160, .y = 100, .xalign = ALIGN_CENTER, .type = MENUEL_TEXTBOX, .textbox.max = 21, .textbox.text = connaddr },
    { .x = 160, .y = 120, .xalign = ALIGN_CENTER, .type = MENUEL_BUTTON, .button.lump = NULL, .button.callback = mainmenu_connconncallback },
};
static menu_t connmenu = { 3, &connmenuels, 0 };

static menuel_t connectingels[] = 
{
    { .x = 160, .y = 100, .xalign = ALIGN_CENTER, .type = MENUEL_TEXT, .text.text = connection_log, .text.width = 240 },
};
static menu_t connecting = { 1, &connectingels, 0 };

static menu_t *curmenu = &mainmenu;

void mainmenu_doconnect(const char* host, int port)
{
    beginconnection();
    curmenu = &connecting;
    EM_ASM({connectToGame(UTF8ToString($0), $1);}, host, port);
}

void mainmenu_connconncallback(void)
{
    char *str, *colon;
    int port;
    char addr[16] = {};
    char portstr[6] = {};

    str = connmenu.els[1].textbox.text;

    // isn't there a string splitting function for this in c or something
    for(colon=str; *colon; colon++)
        if(*colon == ':')
            break;

    port = 8080;
    if(*colon)
    {
        if(colon - str > 15)
            return;
        strncpy(addr, str, colon - str);
        if(strlen(str) - (colon-str+1) > 5)
            return;
        strncpy(portstr, colon + 1, strlen(str) - (colon-str+1));
        port = atoi(portstr);
    }
    else
    {
        if(strlen(str) > 15)
            return;
        strncpy(addr, str, 15);
    }

    mainmenu_doconnect(addr, port);
}

void mainmenu_mainconncallback(void)
{
    curmenu = &connmenu;
}

void mainmenu_findlumps(void)
{
    backgroundlump = wad_findlump("TITLEPIC", true);

    mainmenuels[0].button.lump = wad_findlump("M_CGAME", true);
    mainmenuels[1].button.lump = wad_findlump("M_OPTION", true);

    connmenuels[2].button.lump = mainmenuels[0].button.lump;
}

void mainmenu_draw(float time, bool select, bool press, bool left, bool right, bool backspace)
{
    drawscreen = &screens[SCR_MENU];
    
    if(backgroundlump)
    {
        wad_cache(backgroundlump);
        draw_scaledpic(backgroundlump->cache, NULL, colormap->maps[0], 0, 0);
    }

    menu_input(curmenu, time, select, press, left, right, backspace);
    menu_draw(curmenu, time);

    if(curmenu == &connecting && connectionfailed && press)
        curmenu = &connmenu;
}

void mainmenu_init(void)
{

}