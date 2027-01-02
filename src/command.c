#include "command.h"

#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "doommath.h"
#include "move.h"

cmdcode_e command_retcode = CMD_SUCCESS;

cvar_t command_sharedcvars[] =
{
    { .name = "gravity", .permission = 1, .value = &move_gravity, .min = -INFINITY, .max = INFINITY, .save = false, },
    { .name = "aircontrol", .permission = 1, .value = &move_aircontrol, .min = 0, .max = 1, .save = false, },
};

int command_nsharedcvar = sizeof(command_sharedcvars) / sizeof(cvar_t);

static bool command_trycvar(cvar_t* cvar, int argc, const char** argv, int permission)
{
    float f;
    char *endptr;

    if(strcasecmp(argv[0], cvar->name))
        return false;
    
    if(argc == 1)
    {
        command_retcode = CMD_SUCCESS;
        if(cvar->value)
            command_printf("%s = %f\n", cvar->name, *cvar->value);
        return true;
    }

    if(argc != 2)
    {
        command_retcode = CMD_SYNTAX;
        command_printf("expected 2 arguments, got %d\n", argc);
        return true;
    }

    f = strtof(argv[1], &endptr);
    if(endptr == argv[1] || *endptr || isnan(f) || !isfinite(f))
    {
        command_retcode = CMD_SYNTAX;
        command_printf("expected a number for argument 1\n");
        return true;
    }

    if(permission < cvar->permission)
    {
        command_retcode = CMD_PERMISSION;
        command_printf("this command requires higher permission\n");
        return true;
    }

    if(!cvar->value)
    {
        command_retcode = CMD_SUCCESS;
        return true;
    }

    f = CLAMP(f, cvar->min, cvar->max);
    *cvar->value = f;

    command_retcode = CMD_SUCCESS;
    return true;
}

static bool command_parseargs(int argc, const char** argv, int permission)
{
    int i;

    char *endptr;
    float f;

    if(!argc)
        return false;

    if(argc == 1 && (argv[0][0] == '+' || argv[0][0] == '-'))
    {
        argv[1] = argv[0][0] == '+' ? "1" : "0";
        argv[0]++;
        argc = 2;
    }

    for(i=0; i<command_ncvar; i++)
        if(command_trycvar(&cvars[i], argc, argv, permission))
            return true;
    
    if(command_parseshared)
    {
        for(i=0; i<command_nsharedcvar; i++)
            if(command_trycvar(&command_sharedcvars[i], argc, argv, permission))
            {
                command_setshared(i, *command_sharedcvars[i].value);
                return true;
            }
    }

    for(i=0; i<command_nccmd; i++)
    {
        if(strcasecmp(argv[0], ccmds[i].name))
            continue;
        
        if(permission < ccmds[i].permission)
        {
            command_retcode = CMD_PERMISSION;
            command_printf("this command requires higher permission\n");
            return true;
        }

        if(ccmds[i].callback)
            ccmds[i].callback(argc, argv);
        return true;
    }

    return false;
}

void command_parse(const char* msg, int permission)
{
    int i;

    int nargs, curarglen;
    bool quoted;
    char args[COMMAND_MAXARG][COMMAND_MAXARGLEN+1];
    const char *argv[COMMAND_MAXARG];

    command_retcode = CMD_SUCCESS;

    memset(args, 0, sizeof(args));

    for(i=0; msg[i]&&msg[i]<=' '; i++);
    
    if(!msg[i])
    {
        command_retcode = CMD_COMMAND;
        command_printf("no command given\n");
        return;
    }

    nargs = curarglen = 0;
    quoted = false;
    while(1)
    {
        if(quoted && !msg[i])
        {
            command_retcode = CMD_SYNTAX;
            command_printf("missing closing quote\n");
            return;
        }

        if(!quoted && msg[i] <= ' ')
        {
            nargs++;
            curarglen = 0;
            for(; msg[i]&&msg[i]<=' '; i++);
            if(!msg[i])
                break;
            continue;
        }

        if(nargs >= COMMAND_MAXARG)
        {
            command_retcode = CMD_SYNTAX;
            command_printf("too many arguments\n");
            return;
        }

        if(msg[i] == '"')
        {
            quoted = !quoted;
            i++;
            continue;
        }

        if(curarglen >= COMMAND_MAXARGLEN)
        {
            command_retcode = CMD_SYNTAX;
            command_printf("argument %d is too long\n", nargs);
            return;
        }

        args[nargs][curarglen++] = msg[i++];
    }

    for(i=0; i<nargs; i++)
        argv[i] = args[i];

    if(command_parseargs(nargs, argv, permission))
        return;

    command_fallback(msg, permission);
}