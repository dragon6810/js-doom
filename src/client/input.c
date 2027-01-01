#include "input.h"

#include "command.h"
#include "connection.h"
#include "level.h"
#include "netchan.h"
#include "player.h"

#define BIND_MAXCMD 4

typedef struct
{
    char press[COMMAND_MAXARGLEN+1];
    char release[COMMAND_MAXARGLEN+1];
} bind_t;

char input_typechar = 0;
bool input_buttonsdown[NUM_KEYS] = {};
bool input_wasdown[NUM_KEYS] = {};
input_button_e input_lastbutton = SDL_SCANCODE_UNKNOWN;

float input_forward = 0;
float input_back = 0;
float input_left = 0;
float input_right = 0;
float input_fire = 0;
float input_sprint = 1;
float input_turnl = 0;
float input_turnr = 0;

static const Uint8* sdlkeystates;

static bind_t binds[NUM_KEYS][BIND_MAXCMD] = {};

const char *autobinds[] =
{
    "bind w +cl_forward",
    "bind s +cl_back",
    "bind a +cl_left",
    "bind d +cl_right",
    "bind \"left shift\" -cl_sprint",
    "bind i +cl_fire",
    "bind space use",
    "bind tab +cl_leaderboard",
    "bind j +cl_turnleft",
    "bind l +cl_turnright",
    "bind 1 \"switchwpn 1\"",
    "bind 2 \"switchwpn 2\"",
    "bind 3 \"switchwpn 3\"",
    "bind 4 \"switchwpn 4\"",
    "bind 5 \"switchwpn 5\"",
    "bind 6 \"switchwpn 6\"",
    "bind 7 \"switchwpn 7\"",
};

void input_init(void)
{
    int i;

    sdlkeystates = SDL_GetKeyboardState(NULL);

    for(i=0; i<sizeof(autobinds)/sizeof(char*); i++)
        command_parse(autobinds[i], 0);
}

void input_poll(void)
{
    int i;

    SDL_Event e;

    input_typechar = 0;
    input_lastbutton = SDL_SCANCODE_UNKNOWN;

    SDL_PumpEvents();
    while(SDL_PollEvent(&e))
    {
        if(e.type == SDL_TEXTINPUT)
            input_typechar = e.text.text[0];
        if(e.type == SDL_KEYDOWN)
        {
            if(!e.key.repeat)
                input_lastbutton = e.key.keysym.scancode;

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

    for(i=0; i<SDL_NUM_SCANCODES; i++)
        input_buttonsdown[i] = sdlkeystates[i] != 0;
}

void input_consume(void)
{
    int i;

    input_typechar = 0;
    input_lastbutton = SDL_SCANCODE_UNKNOWN;
    for(i=0; i<NUM_KEYS; i++)
        input_buttonsdown[i] = false;
}

bool input_bind(input_button_e action, const char* cmd)
{
    int i;

    char press[COMMAND_MAXARGLEN+1], release[COMMAND_MAXARGLEN+1];

    press[0] = 0;
    release[0] = 0;

    if(cmd[0] == '+')
    {
        snprintf(press, sizeof(press), "+%s", cmd + 1);
        snprintf(release, sizeof(release), "-%s", cmd + 1);
    }
    else if(cmd[0] == '-')
    {
        snprintf(press, sizeof(press), "-%s", cmd + 1);
        snprintf(release, sizeof(release), "+%s", cmd + 1);
    }
    else
    {
        snprintf(press, sizeof(press), "%s", cmd);
    }

    for(i=0; i<BIND_MAXCMD; i++)
    {
        if(binds[action][i].press[0] || binds[action][i].release[0])
            continue;
        
        strcpy(binds[action][i].press, press);
        strcpy(binds[action][i].release, release);
        
        return true;
    }

    strcpy(command_output, "binds full for this key");
    return false;
}

bool input_unbind(input_button_e action)
{
    int i;

    for(i=0; i<BIND_MAXCMD; i++)
        binds[action][i].press[0] = binds[action][i].release[0] = 0;
    
    return true;
}

void input_runbinds(void)
{
    int i, j;

    for(i=0; i<NUM_KEYS; i++)
    {
        if(input_buttonsdown[i] == input_wasdown[i])
            continue;
        input_wasdown[i] = input_buttonsdown[i];
        for(j=0; j<BIND_MAXCMD; j++)
        {
            if(input_buttonsdown[i] && binds[i][j].press[0])
                command_parse(binds[i][j].press, 0);
            else if(!input_buttonsdown[i] && binds[i][j].release[0])
                command_parse(binds[i][j].release, 0);
        }
    }
}

void input_releaseall(void)
{
    int i, j;

    for(i=0; i<NUM_KEYS; i++)
        for(j=0; j<BIND_MAXCMD; j++)
            if(binds[i][j].release[0])
                command_parse(binds[i][j].release, 0);
}

static weapon_e pendwpn = WEAPON_NONE;
static float turntime = 0;

playercmd_t input_buildcmd(float ft)
{
    playercmd_t inputcmd;
    angle_t turnspeed;

    inputcmd.flags = 0;
    inputcmd.switchwpn = pendwpn;
    pendwpn = WEAPON_NONE;
    inputcmd.frametime = ft;

    if(input_forward != 0) inputcmd.flags |= CMD_FORWARD;
    if(input_back != 0) inputcmd.flags |= CMD_BACK;
    if(input_left != 0) inputcmd.flags |= CMD_LEFT;
    if(input_right != 0) inputcmd.flags |= CMD_RIGHT;
    if(input_fire != 0) inputcmd.flags |= CMD_FIRE;
    if(input_sprint != 0) inputcmd.flags |= CMD_SPRINT;

    if(player.mobj)
        inputcmd.angle = mobjs[serverconn.edict].info.angle;
    if(input_turnl == 0 && input_turnr == 0)
        turntime = 0;
    else
        turntime += inputcmd.frametime;
    
    turnspeed = 940 << 16;
    if(turntime < 6.0 / 35.0)
        turnspeed >>= 1;
    if(input_turnl != 0) inputcmd.angle += (angle_t) ((float) turnspeed * 35.0 * inputcmd.frametime);
    if(input_turnr != 0) inputcmd.angle -= (angle_t) ((float) turnspeed * 35.0 * inputcmd.frametime);

    return inputcmd;
}

input_button_e input_findbind(const char* cmd)
{
    int i, j;

    for(i=0; i<NUM_KEYS; i++)
        for(j=0; j<BIND_MAXCMD; j++)
            if(!strcasecmp(cmd, binds[i][j].press))
                return i;
    
    return SDL_SCANCODE_UNKNOWN;
}

void input_rebind(input_button_e key, const char* cmd)
{
    input_button_e old;

    while((old = input_findbind(cmd)) != SDL_SCANCODE_UNKNOWN)
        input_unbind(old);

    if(key == SDL_SCANCODE_UNKNOWN)
        return;
    input_unbind(key);
    input_bind(key, cmd);
}

void input_unbindall(void)
{
    int i;

    for(i=0; i<NUM_KEYS; i++)
        input_unbind(i);
}

void input_writebinds(char* buf, int size)
{
    int i, j, len;

    buf[0] = len = 0;
    for(i=0; i<NUM_KEYS; i++)
        for(j=0; j<BIND_MAXCMD && len<size; j++)
            if(binds[i][j].press[0])
                len += snprintf(buf + len, size - len, "bind \"%s\" \"%s\"\n", input_getbtnname(i), binds[i][j].press);
}

input_button_e input_findbtn(const char* name)
{
    int i;

    for(i=KEY_MOUSE1; i<NUM_KEYS; i++)
        if(!strcasecmp(name, input_getbtnname(i)))
            return i;

    return SDL_GetScancodeFromName(name);
}

const char* input_getbtnname(input_button_e btn)
{
    switch(btn)
    {
    case KEY_MOUSE1:
        return "mouse1";
    case KEY_MOUSE2:
        return "mouse2";
    case KEY_MOUSE3:
        return "mouse3";
    default:
        return SDL_GetScancodeName(btn);
    }
}

void input_bindcmd(int argc, char** argv)
{
    input_button_e button;

    if(argc != 3)
    {
        strcpy(command_output, "expected 3 arguments");
        command_retcode = CMD_SYNTAX;
        return;
    }

    button = input_findbtn(argv[1]);
    if(button == SDL_SCANCODE_UNKNOWN)
    {
        snprintf(command_output, COMMAND_MAXOUTPUT, "unkown input \"%s\"", argv[1]);
        command_retcode = CMD_SYNTAX;
        return;
    }

    input_bind(button, argv[2]);
}

void input_unbindcmd(int argc, char** argv)
{
    input_button_e button;

    if(argc != 2)
    {
        strcpy(command_output, "expected 2 arguments");
        command_retcode = CMD_SYNTAX;
        return;
    }

    button = input_findbtn(argv[1]);
    if(button == SDL_SCANCODE_UNKNOWN)
    {
        snprintf(command_output, COMMAND_MAXOUTPUT, "unkown input \"%s\"", argv[1]);
        command_retcode = CMD_SYNTAX;
        return;
    }

    input_unbind(button);
}

void input_usecmd(int argc, char** argv)
{
    netbuf_t netbuf;

    if(level_episode == -1 || level_map == -1 || !player.mobj)
        return;

    if(!player.mobj->info.health)
    {
        netbuf_init(&netbuf);
        netbuf_writeu8(&netbuf, CSV_RESPAWN);
        netchan_queue(&serverconn.chan, &netbuf);
        netbuf_free(&netbuf);
        return;
    }

    netbuf_init(&netbuf);
    netbuf_writeu8(&netbuf, CSV_USE);
    netchan_queue(&serverconn.chan, &netbuf);
    netbuf_free(&netbuf);
}

void input_switchwpncmd(int argc, char** argv)
{
    char *endptr;
    int wpnnum;

    if(argc != 2)
    {
        strcpy(command_output, "expected 2 arguments");
        command_retcode = CMD_SYNTAX;
        return;
    }

    wpnnum = strtol(argv[1], &endptr, 10);
    if(*endptr || endptr == argv[1])
    {
        strcpy(command_output, "expected integer for argument 1");
        command_retcode = CMD_SYNTAX;
        return;
    }

    if(!INRANGE(wpnnum, 1, NUM_WEAPONS - 1))
    {
        snprintf(command_output, COMMAND_MAXOUTPUT, "expected integer from %d to %d for argument 1", 1, NUM_WEAPONS - 1);
        command_retcode = CMD_SYNTAX;
        return;
    }

    pendwpn = wpnnum - 1;
}