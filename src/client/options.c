#include "options.h"

#include "controls.h"
#include "menu.h"

float options_sfxvol = VOLUME_MAX;
float options_musvol = VOLUME_MAX;

static menuel_t optionsels[] =
{
    { .x = 160, .y = 40, .xalign = ALIGN_CENTER, .type = MENUEL_PIC },
    { .x = 160, .y = 56, .xalign = ALIGN_CENTER, .type = MENUEL_PIC },
    { .x = 160, .y = 72, .xalign = ALIGN_CENTER, .type = MENUEL_SLIDER, .slider.value = &options_sfxvol, .slider.max = VOLUME_MAX },
    { .x = 160, .y = 96, .xalign = ALIGN_CENTER, .type = MENUEL_PIC },
    { .x = 160, .y = 112, .xalign = ALIGN_CENTER, .type = MENUEL_SLIDER, .slider.value = &options_musvol, .slider.max = VOLUME_MAX },
    { .x = 160, .y = 126, .xalign = ALIGN_CENTER, .type = MENUEL_BUTTON, .button.text = "controls", .button.callback = controls_open },
};
static menu_t options = { sizeof(optionsels) / sizeof(menuel_t), optionsels, NULL, false, false, 2, 0, NULL, NULL, NULL, NULL };

void options_findlumps(void)
{
    optionsels[0].pic.lump = wad_findlump("M_DOOM", true);
    optionsels[1].pic.lump = wad_findlump("M_SFXVOL", true);
    optionsels[3].pic.lump = wad_findlump("M_MUSVOL", true);
}

void options_open(void)
{
    options.parent = curmenu;
    options.darken = curmenu ? curmenu->darken : 0;
    options.selection = 2;
    curmenu = &options;
}