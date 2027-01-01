#include "command.h"

#include "hud.h"
#include "input.h"
#include "leaderboard.h"
#include "options.h"

cvar_t cvars[] =
{
    { .name = "cl_showfps", .permission = 0, .value = &hud_showfps, .min = 0, .max = 1, .save = true, },
    { .name = "cl_forward", .permission = 0, .value = &input_forward, .min = 0, .max = 1, .save = false, },
    { .name = "cl_back", .permission = 0, .value = &input_back, .min = 0, .max = 1, .save = false, },
    { .name = "cl_left", .permission = 0, .value = &input_left, .min = 0, .max = 1, .save = false, },
    { .name = "cl_right", .permission = 0, .value = &input_right, .min = 0, .max = 1, .save = false, },
    { .name = "cl_sprint", .permission = 0, .value = &input_sprint, .min = 0, .max = 1, .save = false, },
    { .name = "cl_fire", .permission = 0, .value = &input_fire, .min = 0, .max = 1, .save = false, },
    { .name = "cl_leaderboard", .permission = 0, .value = &leaderboard_show, .min = 0, .max = 1, .save = false, },
    { .name = "cl_turnleft", .permission = 0, .value = &input_turnl, .min = 0, .max = 1, .save = false, },
    { .name = "cl_turnright", .permission = 0, .value = &input_turnr, .min = 0, .max = 1, .save = false, },
    { .name = "cl_sfxvol", .permission = 0, .value = &options_sfxvol, .min = 0, .max = VOLUME_MAX, .save = true, },
    { .name = "cl_musvol", .permission = 0, .value = &options_musvol, .min = 0, .max = VOLUME_MAX, .save = true, },
};
ccmd_t ccmds[] =
{
    { .name = "bind", .permission = 0, .callback = input_bindcmd, },
    { .name = "unbind", .permission = 0, .callback = input_unbindcmd, },
    { .name = "use", .permission = 0, .callback = input_usecmd, },
    { .name = "switchwpn", .permission = 0, .callback = input_switchwpncmd, },
};
int command_ncvar = sizeof(cvars) / sizeof(cvar_t);
int command_nccmd = sizeof(ccmds) / sizeof(ccmd_t);