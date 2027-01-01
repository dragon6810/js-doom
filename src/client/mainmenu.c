#include "mainmenu.h"

#include <stdlib.h>
#include <string.h>

#include <emscripten.h>

#include "client.h"
#include "connection.h"
#include "draw.h"
#include "menu.h"
#include "options.h"
#include "rand.h"
#include "snd.h"
#include "wad.h"

void mainmenu_mainconncallback(void);
void mainmenu_connconncallback(void);

lumpinfo_t *backgroundlump = NULL;
static menuel_t mainmenuels[] = 
{
    { .x = 160, .y = 40, .xalign = ALIGN_CENTER, .type = MENUEL_PIC, .pic.lump = NULL },
    { .x = 160, .y = 100, .xalign = ALIGN_CENTER, .type = MENUEL_BUTTON, .button.lump = NULL, .button.callback = mainmenu_mainconncallback },
    { .x = 160, .y = 120, .xalign = ALIGN_CENTER, .type = MENUEL_BUTTON, .button.lump = NULL, .button.callback = options_open },
};
static menu_t mainmenu = { 3, &mainmenuels, NULL, false, false, 1, 0, NULL, NULL, NULL, NULL };

#define CONNADDR_MAX 24

static char connaddr[CONNADDR_MAX+1] = "deadbird.software";
static menuel_t connmenuels[] = 
{
    { .x = 160, .y = 40, .xalign = ALIGN_CENTER, .type = MENUEL_PIC, .pic.lump = NULL },
    { .x = 160, .y = 80, .xalign = ALIGN_CENTER, .type = MENUEL_TEXTBOX, .textbox.max = PLAYER_MAXNAME, .textbox.text = player.name, .textbox.width = 25 },
    { .x = 160, .y = 100, .xalign = ALIGN_CENTER, .type = MENUEL_TEXTBOX, .textbox.max = CONNADDR_MAX, .textbox.text = connaddr, .textbox.width = 25 },
    { .x = 160, .y = 120, .xalign = ALIGN_CENTER, .type = MENUEL_BUTTON, .button.lump = NULL, .button.callback = mainmenu_connconncallback },
};
static menu_t connmenu = { 4, &connmenuels, &mainmenu, false, false, 1, 0, NULL, NULL, NULL, NULL };

static menuel_t connectingels[] = 
{
    { .x = 160, .y = 40, .xalign = ALIGN_CENTER, .type = MENUEL_PIC, .pic.lump = NULL },
    { .x = 160, .y = 100, .xalign = ALIGN_CENTER, .type = MENUEL_TEXT, .text.text = connection_log, .text.width = 240 },
};
static menu_t connecting = { 2, &connectingels, &connmenu, false, false, -1, 0, NULL, NULL, NULL, NULL };

void mainmenu_doconnect(const char* host, int port)
{
    beginconnection();
    curmenu = &connecting;
    connecting.lockescape = true;
    EM_ASM({connectToGame(UTF8ToString($0), $1);}, host, port);
}

void mainmenu_connconncallback(void)
{
    char *colon;
    int port;
    char addr[CONNADDR_MAX+1];

    strcpy(addr, connaddr);

    port = 8080;
    colon = strchr(addr, ':');
    if(colon)
    {
        *colon = 0;
        port = atoi(colon + 1);
        if(port <= 0 || port > 65535)
            return;
    }

    if(!addr[0])
        return;

    mainmenu_doconnect(addr, port);
}

void mainmenu_mainconncallback(void)
{
    curmenu = &connmenu;
}

void mainmenu_findlumps(void)
{
    backgroundlump = wad_findlump("TITLEPIC", true);

    mainmenuels[0].pic.lump = connmenuels[0].pic.lump = connectingels[0].pic.lump
    = wad_findlump("M_DOOM", true);

    mainmenuels[1].button.lump = wad_findlump("M_CGAME", true);
    mainmenuels[2].button.lump = wad_findlump("M_OPTION", true);

    connmenuels[3].button.lump = mainmenuels[1].button.lump;
}

void mainmenu_draw(void)
{
    drawscreen = &screens[SCR_MENU];
    
    if(backgroundlump)
    {
        wad_cache(backgroundlump);
        draw_scaledpic(backgroundlump->cache, NULL, colormap->maps[0], 0, 0);
    }
}

void mainmenu_init(void)
{

}

void mainmenu_open(void)
{
    curmenu = &mainmenu;
    snd_playsoundlocal(sfx_swtchn);
}

void mainmenu_failconn(void)
{
    curmenu = &connecting;
    connecting.lockescape = false;
}