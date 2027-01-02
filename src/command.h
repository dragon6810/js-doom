#ifndef _COMMAND_H
#define _COMMAND_H

#include <stdbool.h>

#define CVAR_MAXNAME 24
#define CCMD_MAXNAME CVAR_MAXNAME
#define COMMAND_MAXARG 8
#define COMMAND_MAXARGLEN 24
#define COMMAND_MAXCOMMAND 128

typedef enum
{
    CMD_SUCCESS=0, // went well
    CMD_COMMAND, // unknown command
    CMD_PERMISSION, // inadequate permission
    CMD_SYNTAX, // command argument syntax is bad
    CMD_FAILED, // something else failed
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
extern cmdcode_e command_retcode;

extern cvar_t command_sharedcvars[];
extern int command_nsharedcvar;

void command_parse(const char* msg, int permission);

// client or server commands.c
extern cvar_t cvars[];
extern ccmd_t ccmds[];
extern int command_ncvar;
extern int command_nccmd;

extern const bool command_parseshared;

void command_printf(const char* fmt, ...);
void command_setshared(int id, float value);
bool command_fallback(const char* msg, int permission);

#endif