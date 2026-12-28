#include "command.h"

#include "hud.h"

cvar_t cvars[] =
{
    { .name = "cl_showfps", .permission = 0, .value = &hud_showfps, .min = 0, .max = 1 },
};
int command_ncvar = sizeof(cvars) / sizeof(cvar_t);