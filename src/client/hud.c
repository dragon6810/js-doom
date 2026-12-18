#include "hud.h"

#include "draw.h"
#include "menu.h"
#include "round.h"

#define CROSSHAIR_THICKNESS 2
#define CROSSHAIR_GAP 2
#define CROSSHAIR_LENGTH 3

static void hud_drawtimer(void)
{
    int minutes, seconds;
    int x, y;
    char levelstr[5], timestr[6];

    snprintf(levelstr, 5, "e%1dm%1d\n", level_episode, level_map);
    x = (screenwidth - 4 * 8) / 2;
    y = 1;
    draw_drawtext(x, y, levelstr, true);

    if(roundtics < 0)
        return;

    seconds = roundtics / TICRATE;
    minutes = seconds / 60;
    seconds = seconds % 60;

    snprintf(timestr, 6, "%02d:%02d\n", minutes, seconds);
    x = (screenwidth - 5 * 8) / 2;
    y = 1 + 7 + 1;
    draw_drawtext(x, y, timestr, true);
}

static void hud_drawcrosshair(void)
{
    int centerx, centery;

    centerx = screenwidth / 2;
    centery = screenheight / 2;
    draw_invertrect(centerx - CROSSHAIR_THICKNESS / 2, centery - CROSSHAIR_GAP / 2 - CROSSHAIR_LENGTH,
                    centerx + CROSSHAIR_THICKNESS / 2 - 1, centery - CROSSHAIR_GAP / 2 - 1);
    draw_invertrect(centerx - CROSSHAIR_THICKNESS / 2, centery + CROSSHAIR_GAP / 2,
                    centerx + CROSSHAIR_THICKNESS / 2 - 1, centery + CROSSHAIR_GAP / 2 + CROSSHAIR_LENGTH - 1);
    draw_invertrect(centerx - CROSSHAIR_GAP / 2 - CROSSHAIR_LENGTH, centery - CROSSHAIR_THICKNESS / 2,
                    centerx - CROSSHAIR_GAP / 2 - 1, centery + CROSSHAIR_THICKNESS / 2 - 1);
    draw_invertrect(centerx + CROSSHAIR_GAP / 2, centery - CROSSHAIR_THICKNESS / 2,
                    centerx + CROSSHAIR_GAP / 2 + CROSSHAIR_LENGTH - 1, centery + CROSSHAIR_THICKNESS / 2 - 1);
}

void hud_draw(void)
{
    drawscreen = &screens[SCR_LVL];
    
    hud_drawtimer();
    hud_drawcrosshair();
}