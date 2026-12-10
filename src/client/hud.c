#include "hud.h"

#include "draw.h"
#include "menu.h"
#include "round.h"

static void hud_drawtimer(void)
{
    int minutes, seconds;
    int x, y;
    char levelstr[5], timestr[6];

    snprintf(levelstr, 5, "e%1dm%1d\n", level_episode, level_map);
    x = (screenwidth - 4 * 8) / 2;
    y = 1;
    menu_drawtext(x, y, levelstr, true);

    if(roundtics < 0)
        return;

    seconds = roundtics / TICRATE;
    minutes = seconds / 60;
    seconds = seconds % 60;

    snprintf(timestr, 6, "%02d:%02d\n", minutes, seconds);
    x = (screenwidth - 5 * 8) / 2;
    y = 1 + 7 + 1;
    menu_drawtext(x, y, timestr, true);
}

void hud_draw(void)
{
    drawscreen = &screens[SCR_LVL];
    
    hud_drawtimer();
}