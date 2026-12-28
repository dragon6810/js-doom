#include <arpa/inet.h>
#include <emscripten.h>
#include <rand.h>
#include <SDL.h>
#include <stdint.h>
#include <stdio.h>
#include <time.h>
#include <unistd.h>

#include "client.h"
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

void douse(void)
{
    netbuf_t netbuf;

    netbuf_init(&netbuf);
    netbuf_writeu8(&netbuf, CSV_USE);
    netchan_queue(&serverconn.chan, &netbuf);
    netbuf_free(&netbuf);
}

void dorespawn(void)
{
    netbuf_t netbuf;

    netbuf_init(&netbuf);
    netbuf_writeu8(&netbuf, CSV_RESPAWN);
    netchan_queue(&serverconn.chan, &netbuf);
    netbuf_free(&netbuf);
}

bool uselastframe = false;
bool openleaderboard = false;
float turntime = 0;

void gatherinput(void)
{
    SDL_Event e;
    angle_t turnspeed;

    sendinputs = true;
    inputcmd.flags = 0;
    inputcmd.switchwpn = WEAPON_NONE;

    input_typechar = 0;

    SDL_PumpEvents();
    while(SDL_PollEvent(&e))
    {
        if(e.type == SDL_TEXTINPUT)
            input_typechar = e.text.text[0];
        if(e.type == SDL_KEYDOWN)
        {
            switch(e.key.keysym.scancode)
            {
            case SDL_SCANCODE_BACKSPACE:
                input_typechar = '\b';
                break;
            case SDL_SCANCODE_UP:
                input_typechar = TYPECHAR_UP;
                break;
            case SDL_SCANCODE_DOWN:
                input_typechar = TYPECHAR_DOWN;
                break;
            case SDL_SCANCODE_LEFT:
                input_typechar = TYPECHAR_LEFT;
                break;
            case SDL_SCANCODE_RIGHT:
                input_typechar = TYPECHAR_RIGHT;
                break;
            case SDL_SCANCODE_TAB:
                input_typechar = '\t';
                break;
            case SDL_SCANCODE_RETURN:
            case SDL_SCANCODE_KP_ENTER:
                if(!e.key.repeat)
                    input_typechar = '\n';
                break;
            case SDL_SCANCODE_ESCAPE:
                if(!e.key.repeat)
                    input_typechar = TYPECHAR_ESC;
                break;
            default:
            break;
            }
        }
    }
    console_input();

    if(keystates[SDL_SCANCODE_W]) inputcmd.flags |= CMD_FORWARD;
    if(keystates[SDL_SCANCODE_S]) inputcmd.flags |= CMD_BACK;
    if(keystates[SDL_SCANCODE_A]) inputcmd.flags |= CMD_LEFT;
    if(keystates[SDL_SCANCODE_D]) inputcmd.flags |= CMD_RIGHT;
    if(keystates[SDL_SCANCODE_RCTRL] || keystates[SDL_SCANCODE_RALT] || keystates[SDL_SCANCODE_RSHIFT]) inputcmd.flags |= CMD_FIRE;
    inputcmd.flags |= CMD_SPRINT;
    if(keystates[SDL_SCANCODE_LSHIFT]) inputcmd.flags &= ~CMD_SPRINT;

    if(keystates[SDL_SCANCODE_1]) inputcmd.switchwpn = WEAPON_FIST;
    if(keystates[SDL_SCANCODE_2]) inputcmd.switchwpn = WEAPON_PIST;
    if(keystates[SDL_SCANCODE_3]) inputcmd.switchwpn = WEAPON_SHOT;
    if(keystates[SDL_SCANCODE_4]) inputcmd.switchwpn = WEAPON_CHAIN;
    if(keystates[SDL_SCANCODE_5]) inputcmd.switchwpn = WEAPON_ROCKET;
    if(keystates[SDL_SCANCODE_6]) inputcmd.switchwpn = WEAPON_PLASMA;
    if(keystates[SDL_SCANCODE_7]) inputcmd.switchwpn = WEAPON_BFG;

    if(player.mobj)
        inputcmd.angle = mobjs[serverconn.edict].info.angle;
    if(!keystates[SDL_SCANCODE_LEFT] && !keystates[SDL_SCANCODE_RIGHT])
        turntime = 0;
    else
        turntime += inputcmd.frametime;
    
    turnspeed = 940 << 16;
    if(turntime < 6.0 / 35.0)
        turnspeed >>= 1;
    if(keystates[SDL_SCANCODE_LEFT]) inputcmd.angle += (angle_t) ((float) turnspeed * 35.0 * inputcmd.frametime);
    if(keystates[SDL_SCANCODE_RIGHT]) inputcmd.angle -= (angle_t) ((float) turnspeed * 35.0 * inputcmd.frametime);

    openleaderboard = keystates[SDL_SCANCODE_TAB];

    if(console_isopen() || curmenu)
    {
        inputcmd.flags = 0;
        if(player.mobj)
            inputcmd.angle = mobjs[serverconn.edict].info.angle;
        turntime = 0;
        inputcmd.switchwpn = WEAPON_NONE;
        openleaderboard = false;
    }

    if(!console_isopen() && !curmenu && keystates[SDL_SCANCODE_SPACE])
    {
        if(!uselastframe)
        {
            if(level_episode != -1 && level_map != -1 && player.mobj)
            {
                if(player.mobj->info.health)
                    douse();
                else
                    dorespawn();
            }
            uselastframe = true;
        }
    }
    else
        uselastframe = false;
}

static void display(float frametime, float curtime, float progtime)
{
    switch(curgs)
    {
    case CLGS_MAINMENU:
        mainmenu_draw();
        if(!console_isopen())
            menu_input(curmenu, progtime);
        menu_draw(curmenu, progtime);
        if(!curmenu && input_typechar && input_typechar != TYPECHAR_ESC)
            mainmenu_open();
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
            if(openleaderboard)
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

        if(!curmenu && input_typechar == TYPECHAR_ESC)
        {
            gamemenu_open();
            input_typechar = 0;
        }
        if(!console_isopen())
            menu_input(curmenu, progtime);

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

    gatherinput();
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

    emscripten_set_main_loop(loop, 0, 1);

    return 0;
}