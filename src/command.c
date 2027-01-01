#include "command.h"

#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "doommath.h"

char command_output[COMMAND_MAXOUTPUT+1] = {};
cmdcode_e command_retcode = CMD_SUCCESS;

static void command_parseargs(int argc, const char** argv, int permission)
{
    int i;

    char *endptr;
    float f;

    if(!argc)
        return;

    if(argc == 1 && (argv[0][0] == '+' || argv[0][0] == '-'))
    {
        argv[1] = argv[0][0] == '+' ? "1" : "0";
        argv[0]++;
        argc = 2;
    }

    for(i=0; i<command_ncvar; i++)
    {
        if(strcasecmp(argv[0], cvars[i].name))
            continue;
        
        if(argc != 2)
        {
            command_retcode = CMD_SYNTAX;
            sprintf(command_output, "expected 2 arguments, got %d", argc);
            return;
        }

        f = strtof(argv[1], &endptr);
        if(endptr == argv[1] || *endptr)
        {
            command_retcode = CMD_SYNTAX;
            sprintf(command_output, "expected a number for argument 1");
            return;
        }

        if(permission < cvars[i].permission)
        {
            command_retcode = CMD_PERMISSION;
            sprintf(command_output, "this command requires higher permission");
            return;
        }

        if(!cvars[i].value)
        {
            command_retcode = CMD_SUCCESS;
            return;
        }

        f = CLAMP(f, cvars[i].min, cvars[i].max);
        *cvars[i].value = f;

        command_retcode = CMD_SUCCESS;
        sprintf(command_output, "%s = %f", cvars[i].name, *cvars[i].value);
        return;
    }

    for(i=0; i<command_nccmd; i++)
    {
        if(strcasecmp(argv[0], ccmds[i].name))
            continue;
        
        if(permission < ccmds[i].permission)
        {
            command_retcode = CMD_PERMISSION;
            sprintf(command_output, "this command requires higher permission");
            return;
        }

        if(ccmds[i].callback)
            ccmds[i].callback(argc, argv);
    }
}

void command_parse(const char* msg, int permission)
{
    int i;

    int nargs, curarglen;
    bool quoted;
    char args[COMMAND_MAXARG][COMMAND_MAXARGLEN+1];
    const char *argv[COMMAND_MAXARG];

    command_retcode = CMD_SUCCESS;
    command_output[0] = 0;

    memset(args, 0, sizeof(args));

    for(i=0; msg[i]&&msg[i]<=' '; i++);
    
    if(!msg[i])
    {
        command_retcode = CMD_COMMAND;
        strcpy(command_output, "no command given");
        return;
    }

    nargs = curarglen = 0;
    quoted = false;
    while(1)
    {
        if(quoted && !msg[i])
        {
            command_retcode = CMD_SYNTAX;
            strcpy(command_output, "missing closing quote");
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
            strcpy(command_output, "too many arguments");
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
            sprintf(command_output, "argument %d is too long", nargs);
            return;
        }

        args[nargs][curarglen++] = msg[i++];
    }

    for(i=0; i<nargs; i++)
        argv[i] = args[i];

    command_parseargs(nargs, argv, permission);
}