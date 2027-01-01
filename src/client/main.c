#include <arpa/inet.h>
#include <emscripten.h>
#include <rand.h>
#include <SDL.h>
#include <stdint.h>
#include <stdio.h>
#include <time.h>
#include <unistd.h>

#include "client.h"
#include "config.h"
#include "anim.h"
#include "clsnd.h"
#include "connection.h"
#include "console.h"
#include "draw.h"
#include "gamemenu.h"
#include "hud.h"
#include "input.h"
#include "intermission.h"
#include "leaderboard.h"
#include "level.h"
#include "mainmenu.h"
#include "menu.h"
#include "mus.h"
#include "net.h"
#include "options.h"
#include "player.h"
#include "predict.h"
#include "rand.h"
#include "render.h"
#include "ripples.h"
#include "round.h"
#include "screen.h"
#include "snd.h"
#include "stbar.h"
#include "think.h"
#include "visweapon.h"
#include "wad.h"

int screenwidth;
int screenheight;

const Uint8* keystates;

float starttime;
double lastframetime, lastfpscheck;
int fpsframes;

int framerate = 0;

bool sendinputs;
playercmd_t inputcmd;

player_t player = {};
boardinfo_t leaderboard[MAX_CLIENT] = {};

clgamestate_e curgs = CLGS_MAINMENU, pendgs = CLGS_NONE;

static void display(float frametime, float curtime, float progtime)
{
    input_poll();
    console_input();
    menu_input(curmenu, progtime);
    
    if(curgs == CLGS_CONNECTED && !curmenu && input_typechar == TYPECHAR_ESC)
    {
        gamemenu_open();
        input_consume();
        input_releaseall();
    }
    if(curgs == CLGS_MAINMENU && !curmenu && input_typechar && input_typechar != TYPECHAR_ESC)
    {
        input_consume();
        mainmenu_open();
    }
    
    config_tick(progtime);
    input_runbinds();

    switch(curgs)
    {
    case CLGS_MAINMENU:
        mainmenu_draw();
        menu_draw(curmenu, progtime);
        console_draw();
        break;
    case CLGS_CONNECTED:
        switch(roundphase)
        {
        case PHASE_PLAYING:
            if(!player.mobj)
                break;

            snapentities();
            predictplayer(curtime / 1000.0);

            weaponprediction = false;
            player.lastcmd = inputcmd;
            player_docmd(&player, &inputcmd);
            weapon_tickstate(&player.info.weapon, frametime);
            player_tickviewheight(player.mobj, frametime);
            saveviewheight(serverconn.chan.outseq + 1);

            interpentities(curtime / 1000.0);

            visweapon_tick(inputcmd.frametime);

            viewx = mobjs[serverconn.edict].info.x;
            viewy = mobjs[serverconn.edict].info.y;
            viewz = player_getviewheight(&mobjs[serverconn.edict], progtime);
            viewangle = mobjs[serverconn.edict].info.angle;
            snd_update(viewx, viewy, viewangle);
            ripple_step(frametime);
            anim_tick(frametime);
            render(progtime);
            hud_draw();
            if(leaderboard_show != 0)
                leaderboard_draw();
            menu_draw(curmenu, progtime);
            console_draw();
            stbar_draw();
            break;
        case PHASE_INTERMISSION:
            intermission_draw();
            menu_draw(curmenu, progtime);
            console_draw();
            break;
        default:
            break;
        }

        break;
    default:
        break;
    }
}

void loop(void)
{
    int i;

    int num;

    double curtime, frametime, progtime;

    curtime = emscripten_get_now();
    progtime = curtime / 1000.0 - starttime;
    frametime = (curtime - lastframetime) / 1000.0;
    if(frametime > 0.1) frametime = 0.1;
    inputcmd.frametime = frametime;

    if(curtime - lastfpscheck > 1000)
    {
        framerate = fpsframes;
        fpsframes = 0;
        lastfpscheck = curtime;
    }

    recvfromserver(curtime / 1000.0);

    sendinputs = true;
    inputcmd = input_buildcmd(frametime);
    think(frametime, progtime);

    screen_ticwipe(frametime);
    console_tick(frametime);
    display(frametime, curtime, progtime);

    sendtoserver();

    screen_present();

    lastframetime = curtime;
    fpsframes++;
}

static const char *adjectives[] =
{
    "cool",
    "fast",
    "evil",
    "ancient",
    "little",
    "big",
    "green",
    "hot",
    "cold",
    "frozen"
};

static const char *nouns[] =
{
    "dude",
    "demon",
    "goulash",
    "shoe",
    "strat",
    "john",
    "fella",
    "bird",
    "geezer",
    "rock"
};

int main()
{
    char *adj, *noun;

    starttime = emscripten_get_now() / 1000.0;
    level_isclient = true;

    SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO);

    net_init();
    snd_init();
    player_init();
    mainmenu_init();

    srand((unsigned int)time(NULL));
    adj = adjectives[rand() % 10];
    noun = nouns[rand() % 10];
    snprintf(player.name, PLAYER_MAXNAME, "%s %s", adj, noun);

    wad_load("doom.wad");
    wad_loadcolormap();
    screen_setpal(palettes[0]);
    mainmenu_findlumps();
    gamemenu_findlumps();
    options_findlumps();
    draw_init();
    menu_init();
    intermission_init();
    ripple_init();
    snd_findlumps();

    mus_init();
    mus_startlmp(wad_findlump("D_INTRO", true));

    stbar_makethink();

    screen_initscreens();

    keystates = SDL_GetKeyboardState(NULL);
    input_init();
    config_load();

    emscripten_set_main_loop(loop, 0, 1);

    return 0;
}