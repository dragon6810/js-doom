#include "command.h"

#include <stdarg.h>
#include <stdio.h>

#include "connection.h"
#include "hud.h"
#include "input.h"
#include "leaderboard.h"
#include "net.h"
#include "options.h"
#include "packets.h"
#include "render.h"

const bool command_parseshared = false;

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
    { .name = "cl_showedicts", .permission = 0, .value = &showedicts, .min = 0, .max = 1, .save = false, },
    { .name = "cl_shownavnodes", .permission = 0, .value = &shownavnodes, .min = 0, .max = 1, .save = false, },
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

void command_printf(const char* fmt, ...)
{
    va_list args;

    va_start(args, fmt);
    vprintf(fmt, args);
    va_end(args);
}

void command_setshared(int id, float value)
{

}

bool command_fallback(const char* msg, int permission)
{
    netbuf_t buf;

    netbuf_init(&buf);
    netbuf_writeu8(&buf, CSV_COMMAND);
    netbuf_writedata(&buf, msg, MIN(strlen(msg), COMMAND_MAXCOMMAND));
    netbuf_writeu8(&buf, 0);
    netchan_queue(&serverconn.chan, &buf);
    netbuf_free(&buf);

    return true;
}