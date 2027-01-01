#ifndef _COMMAND_H
#define _COMMAND_H

#include <stdbool.h>

#define COMMAND_MAXOUTPUT 64
#define CVAR_MAXNAME 24
#define CCMD_MAXNAME CVAR_MAXNAME
#define COMMAND_MAXARG 8
#define COMMAND_MAXARGLEN 24

typedef enum
{
    CMD_SUCCESS=0, // went well
    CMD_COMMAND, // unknown command
    CMD_PERMISSION, // inadequate permission
    CMD_SYNTAX, // command argument syntax is bad
} cmdcode_e;

typedef struct
{
    const char name[CVAR_MAXNAME+1];
    int permission;
    float *value;
    float min, max;
    bool save;
} cvar_t;

typedef struct
{
    const char name[CCMD_MAXNAME+1];
    int permission;
    void (*callback)(int argc, char** argv);
} ccmd_t;

// command.c
extern char command_output[COMMAND_MAXOUTPUT+1];
extern cmdcode_e command_retcode;

void command_parse(const char* msg, int permission);

// client or server commands.c
extern cvar_t cvars[];
extern ccmd_t ccmds[];
extern int command_ncvar;
extern int command_nccmd;

#endif