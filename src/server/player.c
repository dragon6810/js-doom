#include "player.h"

#include "client.h"
#include "netchan.h"

void player_damagedir(player_t* player, angle_t relative)
{
    int i;

    int dir;
    netbuf_t buf;

    dir = 0;
    if(relative <= ANG180 && relative >= ANG45)
        dir = -1;
    else if(relative > ANG180 && relative <= -ANG45)
        dir = 1;

    for(i=0; i<MAX_CLIENT; i++)
        if(clients[i].state != CLSTATE_DC && &clients[i].player == player)
            break;
    if(i >= MAX_CLIENT)
        return;

    netbuf_init(&buf);
    netbuf_writeu8(&buf, SVC_DAMAGEDIR);
    netbuf_writei8(&buf, dir);
    netchan_queue(&clients[i].chan, &buf);
    netbuf_free(&buf);
}