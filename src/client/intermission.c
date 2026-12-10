#include "intermission.h"

#include "draw.h"
#include "leaderboard.h"
#include "wad.h"

static lumpinfo_t *background;

void intermission_init(void)
{
    background = wad_findlump("WIMAP0", false);
}

void intermission_draw(void)
{
    drawscreen = &screens[SCR_INTERMISSION];

    wad_cache(background);
    if(background)
        draw_scaledpic(background->cache, NULL, colormap->maps[0], 0, 0);

    leaderboard_draw();
}