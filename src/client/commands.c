#include "command.h"

#include "hud.h"
#include "input.h"

cvar_t cvars[] =
{
    { .name = "cl_showfps", .permission = 0, .value = &hud_showfps, .min = 0, .max = 1 },
    { .name = "cl_forward", .permission = 0, .value = &input_forward, .min = 0, .max = 1 },
    { .name = "cl_back", .permission = 0, .value = &input_back, .min = 0, .max = 1 },
    { .name = "cl_left", .permission = 0, .value = &input_left, .min = 0, .max = 1 },
    { .name = "cl_right", .permission = 0, .value = &input_right, .min = 0, .max = 1 },
};
ccmd_t ccmds[] =
{
    { .name = "bind", .permission = 0, .callback = input_bindcmd, },
    { .name = "unbind", .permission = 0, .callback = input_unbindcmd, },
};
int command_ncvar = sizeof(cvars) / sizeof(cvar_t);
int command_nccmd = sizeof(ccmds) / sizeof(ccmd_t);