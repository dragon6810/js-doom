#include "input.h"

#include "command.h"

#define BIND_MAXCMD 4

typedef struct
{
    char press[COMMAND_MAXARGLEN+1];
    char release[COMMAND_MAXARGLEN+1];
} bind_t;

char input_typechar = 0;
bool input_buttonsdown[NUM_KEYS] = {};
bool input_wasdown[NUM_KEYS] = {};

float input_forward = 0;
float input_back = 0;
float input_left = 0;
float input_right = 0;

static const Uint8* sdlkeystates;

static bind_t binds[NUM_KEYS][BIND_MAXCMD] = {};

const char *autobinds[] =
{
    "bind w +cl_forward",
    "bind s +cl_back",
    "bind a +cl_left",
    "bind d +cl_right",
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

    for(i=0; i<SDL_NUM_SCANCODES; i++)
        input_buttonsdown[i] = sdlkeystates[i] != 0;
}

void input_consume(void)
{
    int i;

    input_typechar = 0;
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

void input_bindcmd(int argc, char** argv)
{
    input_button_e button;

    if(argc != 3)
    {
        strcpy(command_output, "expected 3 arguments");
        command_retcode = CMD_SYNTAX;
        return;
    }

    button = SDL_GetScancodeFromName(argv[1]);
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

    button = SDL_GetScancodeFromName(argv[1]);
    if(button == SDL_SCANCODE_UNKNOWN)
    {
        snprintf(command_output, COMMAND_MAXOUTPUT, "unkown input \"%s\"", argv[1]);
        command_retcode = CMD_SYNTAX;
        return;
    }

    input_unbind(button);
}