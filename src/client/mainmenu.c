#include "mainmenu.h"

#include "draw.h"
#include "menu.h"
#include "wad.h"

void mainmenu_mainconncallback(void);

lumpinfo_t *backgroundlump = NULL;
menuel_t mainmenuels[] = 
{
    { .x = 160, .y = 100, .xalign = ALIGN_CENTER, .type = MENUEL_BUTTON, .button.lump = NULL, .button.callback = mainmenu_mainconncallback },
    { .x = 160, .y = 120, .xalign = ALIGN_CENTER, .type = MENUEL_BUTTON, .button.lump = NULL, .button.callback = NULL },
};
menu_t mainmenu = { 2, &mainmenuels, 0 };

static char connaddr[22] = "localhost:8080";
menuel_t connmenuels[] = 
{
    { .x = 160, .y = 100, .xalign = ALIGN_CENTER, .type = MENUEL_TEXTBOX, .textbox.max = 21, .textbox.text = connaddr },
    { .x = 160, .y = 120, .xalign = ALIGN_CENTER, .type = MENUEL_BUTTON, .button.lump = NULL, .button.callback = NULL },
};
menu_t connmenu = { 2, &connmenuels, 0 };

static menu_t *curmenu = &mainmenu;

void mainmenu_mainconncallback(void)
{
    curmenu = &connmenu;
}

void mainmenu_findlumps(void)
{
    backgroundlump = wad_findlump("TITLEPIC", true);

    mainmenuels[0].button.lump = wad_findlump("M_CGAME", true);
    mainmenuels[1].button.lump = wad_findlump("M_OPTION", true);

    connmenuels[1].button.lump = mainmenuels[0].button.lump;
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
}