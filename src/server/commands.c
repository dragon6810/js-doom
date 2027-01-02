#include "command.h"

#include <stdarg.h>
#include <string.h>

#include "client.h"
#include "net.h"
#include "packets.h"

const bool command_parseshared = true;

cvar_t cvars[] =
{
    
};
ccmd_t ccmds[] =
{
    { .name = "auth", .permission = 0, .callback = client_authcmd, },
    { .name = "clients", .permission = 1, .callback = client_clientscmd, },
};
int command_ncvar = sizeof(cvars) / sizeof(cvar_t);
int command_nccmd = sizeof(ccmds) / sizeof(ccmd_t);

void command_printf(const char* fmt, ...)
{
    va_list args;
    char text[MAX_CLMSG+1];
    netbuf_t buf;

    va_start(args, fmt);
    vsnprintf(text, sizeof(text), fmt, args);
    va_end(args);

    printf("%s", text);

    if(!commandclient || commandclient->state == CLSTATE_DC)
        return;

    netbuf_init(&buf);
    netbuf_writeu8(&buf, SVC_MESSAGE);
    netbuf_writeu8(&buf, CHANNEL_STD);
    netbuf_writedata(&buf, text, strlen(text) + 1);
    netchan_queue(&commandclient->chan, &buf);
    netbuf_free(&buf);
}

void command_setshared(int id, float value)
{
    int i;
    netbuf_t buf;
    
    for(i=0; i<MAX_CLIENT; i++)
    {
        if(clients[i].state == CLSTATE_DC)
            continue;

        netbuf_init(&buf);
        netbuf_writeu8(&buf, SVC_CVAR);
        netbuf_writei16(&buf, id);
        netbuf_writefloat(&buf, value);
        netchan_queue(&clients[i].chan, &buf);
        netbuf_free(&buf);
    }
}

bool command_fallback(const char* msg, int permission)
{
    command_printf("unrecognized command\n");
    return false;
}