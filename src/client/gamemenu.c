#include "gamemenu.h"

#include "connection.h"
#include "menu.h"
#include "snd.h"

static menuel_t gamemenuels[] = 
{
    { .x = 160, .y = 100, .xalign = ALIGN_CENTER, .type = MENUEL_BUTTON, .button.lump = NULL, .button.callback = NULL },
    { .x = 160, .y = 120, .xalign = ALIGN_CENTER, .type = MENUEL_BUTTON, .button.lump = NULL, .button.callback = leaveserver },
};
static menu_t gamemenu = { 2, &gamemenuels, NULL, false, 0, 0 };

void gamemenu_findlumps(void)
{
    gamemenuels[0].button.lump = wad_findlump("M_OPTION", true);
    gamemenuels[1].button.lump = wad_findlump("M_QUITG", true);
}

void gamemenu_open(void)
{
    curmenu = &gamemenu;
    snd_playsoundlocal(sfx_swtchn);
}