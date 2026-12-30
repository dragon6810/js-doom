#include "leaderboard.h"

#include <stdio.h>
#include <string.h>

#include "client.h"
#include "draw.h"
#include "menu.h"
#include "packets.h"
#include "screen.h"

#define LEADERBOARD_CELLPAD 1
#define LEADERBOARD_ENTRYHEIGHT (7 + 2 * LEADERBOARD_CELLPAD)
#define LEADERBOARD_COLOR1 108
#define LEADERBOARD_COLOR2 110
#define LEADERBOARD_NCOLUMN 3
#define LEADERBOARD_MAXNAME 10
#define LEADERBOARD_COLUMNWIDTH (LEADERBOARD_MAXNAME * (8 + 2 * LEADERBOARD_CELLPAD))

float leaderboard_show = 0;

const char *columnnames[LEADERBOARD_NCOLUMN] =
{
    "PLACE",
    "NAME",
    "FRAGS",
};

static boardinfo_t sortedboard[MAX_CLIENT];

static void leaderboard_sort(void)
{
    int i, j;
    boardinfo_t key;

    memcpy(sortedboard, leaderboard, sizeof(sortedboard));

    for(i=1; i<MAX_CLIENT; i++)
    {
        key = sortedboard[i];
        for(j=i-1; j>=0; j--)
        {
            if(sortedboard[j].edict != -1 && (key.edict == -1 || sortedboard[j].frags >= key.frags))
                break;
            sortedboard[j+1] = sortedboard[j];
        }
        sortedboard[j+1] = key;
    }
}

static void leaderboard_drawrow(int x, int y, int w, int index)
{
    boardinfo_t *entry;

    char text[LEADERBOARD_COLUMNWIDTH+1];

    draw_rect((index+1) & 1 ? LEADERBOARD_COLOR2 : LEADERBOARD_COLOR1, x, y, w, LEADERBOARD_ENTRYHEIGHT);

    entry = &sortedboard[index];
    if(entry->edict < 0)
        return;

    snprintf(text, LEADERBOARD_COLUMNWIDTH+1, "%d", index + 1);
    draw_drawtext(x + LEADERBOARD_COLUMNWIDTH * 0 + LEADERBOARD_CELLPAD, y + LEADERBOARD_CELLPAD, text, false);
    snprintf(text, LEADERBOARD_COLUMNWIDTH+1, "%s", entry->name);
    draw_drawtext(x + LEADERBOARD_COLUMNWIDTH * 1 + LEADERBOARD_CELLPAD, y + LEADERBOARD_CELLPAD, text, false);
    snprintf(text, LEADERBOARD_COLUMNWIDTH+1, "%d", entry->frags);
    draw_drawtext(x + LEADERBOARD_COLUMNWIDTH * 2 + LEADERBOARD_CELLPAD, y + LEADERBOARD_CELLPAD, text, false);
}

void leaderboard_draw(void)
{
    int i;

    int w, h;
    int x, y;

    leaderboard_sort();

    h = (MAX_CLIENT + 1) * LEADERBOARD_ENTRYHEIGHT;
    y = (200 - 32 - h) / 2;

    w = LEADERBOARD_COLUMNWIDTH * LEADERBOARD_NCOLUMN;
    x = (320 - w) / 2;

    draw_rect(LEADERBOARD_COLOR1, x, y, w, LEADERBOARD_ENTRYHEIGHT);
    draw_drawtext(x + LEADERBOARD_COLUMNWIDTH * 0 + LEADERBOARD_CELLPAD, y + LEADERBOARD_CELLPAD, columnnames[0], false);
    draw_drawtext(x + LEADERBOARD_COLUMNWIDTH * 1 + LEADERBOARD_CELLPAD, y + LEADERBOARD_CELLPAD, columnnames[1], false);
    draw_drawtext(x + LEADERBOARD_COLUMNWIDTH * 2 + LEADERBOARD_CELLPAD, y + LEADERBOARD_CELLPAD, columnnames[2], false);

    for(i=0; i<MAX_CLIENT; i++)
    {
        leaderboard_drawrow(x, y + (i+1) * LEADERBOARD_ENTRYHEIGHT, w, i);
    }
}