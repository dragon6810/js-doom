#include "hud.h"

#include "client.h"
#include "draw.h"
#include "menu.h"
#include "round.h"

float hud_showfps = 0;

#define CROSSHAIR_THICKNESS 2
#define CROSSHAIR_GAP 2
#define CROSSHAIR_LENGTH 3

static void hud_drawtimer(void)
{
    int minutes, seconds;
    int x, y;
    char levelstr[5], timestr[6];

    snprintf(levelstr, 5, "e%1dm%1d\n", level_episode, level_map);
    x = (320 - 4 * 8) / 2;
    y = 1;
    draw_drawtext(x, y, levelstr, true);

    if(roundtics < 0)
        return;

    seconds = roundtics / TICRATE;
    minutes = seconds / 60;
    seconds = seconds % 60;

    snprintf(timestr, 6, "%02d:%02d\n", minutes, seconds);
    x = (320 - 5 * 8) / 2;
    y = 1 + 7 + 1;
    draw_drawtext(x, y, timestr, true);
}

static void hud_drawcrosshair(void)
{
    int centerx, centery;

    centerx = 320 / 2;
    centery = 200 / 2;
    draw_invertrect(centerx - CROSSHAIR_THICKNESS / 2, centery - CROSSHAIR_GAP / 2 - CROSSHAIR_LENGTH,
                    centerx + CROSSHAIR_THICKNESS / 2 - 1, centery - CROSSHAIR_GAP / 2 - 1);
    draw_invertrect(centerx - CROSSHAIR_THICKNESS / 2, centery + CROSSHAIR_GAP / 2,
                    centerx + CROSSHAIR_THICKNESS / 2 - 1, centery + CROSSHAIR_GAP / 2 + CROSSHAIR_LENGTH - 1);
    draw_invertrect(centerx - CROSSHAIR_GAP / 2 - CROSSHAIR_LENGTH, centery - CROSSHAIR_THICKNESS / 2,
                    centerx - CROSSHAIR_GAP / 2 - 1, centery + CROSSHAIR_THICKNESS / 2 - 1);
    draw_invertrect(centerx + CROSSHAIR_GAP / 2, centery - CROSSHAIR_THICKNESS / 2,
                    centerx + CROSSHAIR_GAP / 2 + CROSSHAIR_LENGTH - 1, centery + CROSSHAIR_THICKNESS / 2 - 1);
}

static void hud_drawfps(void)
{
    char text[9];

    snprintf(text, 8, "%d fps", framerate);
    draw_drawtext(1, 1, text, false);
}

void hud_draw(void)
{
    drawscreen = &screens[SCR_LVL];
    
    hud_drawtimer();
    hud_drawcrosshair();

    if(hud_showfps != 0)
        hud_drawfps();
}