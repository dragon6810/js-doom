#include "gamemenu.h"

#include "connection.h"
#include "menu.h"
#include "options.h"
#include "snd.h"

static menuel_t gamemenuels[] = 
{
    { .x = 160, .y = 40, .xalign = ALIGN_CENTER, .type = MENUEL_PIC, .pic.lump = NULL },
    { .x = 160, .y = 100, .xalign = ALIGN_CENTER, .type = MENUEL_BUTTON, .button.lump = NULL, .button.callback = options_open },
    { .x = 160, .y = 120, .xalign = ALIGN_CENTER, .type = MENUEL_BUTTON, .button.lump = NULL, .button.callback = leaveserver },
};
static menu_t gamemenu = { 3, &gamemenuels, NULL, false, true, 1, 0, NULL, NULL, NULL, NULL };

void gamemenu_findlumps(void)
{
    gamemenuels[0].pic.lump = wad_findlump("M_DOOM", true);
    gamemenuels[1].button.lump = wad_findlump("M_OPTION", true);
    gamemenuels[2].button.lump = wad_findlump("M_QUITG", true);
}

void gamemenu_open(void)
{
    curmenu = &gamemenu;
    snd_playsoundlocal(sfx_swtchn);
}