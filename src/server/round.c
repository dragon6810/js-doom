#include "round.h"

#include <limits.h>

#include "client.h"
#include "netchan.h"
#include "packets.h"
#include "rand.h"
#include "respawner.h"
#include "server.h"

roundphase_e roundphase = -1;
int roundtics = -1;

void server_clev(int ep, int map)
{
    int i;
    netbuf_t buf;

    level_unload();
    level_load(ep, map);
    allocgamestatesectors();
    allocgamestatesides();
    server_filldummygs();
    respawner_clear();

    for(i=0; i<MAX_CLIENT; i++)
    {
        if(clients[i].state != CLSTATE_CONNECTED)
            continue;

        clients[i].player.info.frags = 0;
        spawnplayer(&clients[i]);
        leaderboard[i].frags = 0;
        clients[i].firstdeltaseq = INT_MAX;

        netbuf_init(&buf);
        netbuf_writeu8(&buf, SVC_CHANGELEVEL);
        netbuf_writeu8(&buf, level_episode);
        netbuf_writeu8(&buf, level_map);
        netbuf_writeu8(&buf, SVC_SETPLAYEDICT);
        netbuf_writei32(&buf, (int) (clients[i].player.mobj - mobjs));
        netbuf_writefloat(&buf, clients[i].player.mobj->info.x);
        netbuf_writefloat(&buf, clients[i].player.mobj->info.y);
        netbuf_writeu32(&buf, clients[i].player.mobj->info.angle);
        netchan_queue(&clients[i].chan, &buf);
        netbuf_free(&buf);
    }

    roundphase = PHASE_PLAYING;
    roundtics = ROUND_LEN;
}

void server_intermissionthink(void)
{

}

void server_finishround(void)
{
    int i;
    netbuf_t buf;

    netbuf_init(&buf);
    netbuf_writeu8(&buf, SVC_FINISHROUND);
    for(i=0; i<MAX_CLIENT; i++)
        if(clients[i].state == CLSTATE_CONNECTED)
            netchan_queue(&clients[i].chan, &buf);
    netbuf_free(&buf);

    roundphase = PHASE_INTERMISSION;
    roundtics = INTERMISSION_LEN;

    level_unload();
}

int mappool[] =
{
    1, 1,
    1, 3,
    1, 4,
    1, 7,
    1, 8,
    2, 2,
    2, 5,
    2, 7,
    3, 1,
    3, 6,
};

int smallpool[] =
{
    1, 1, 
    1, 8, 
    2, 8, 
    2, 9, 
    3, 1, 
    3, 6, 
    3, 8
};

void server_pickmap(void)
{
    int i;

    int nclients;
    int tries;
    int pick;
    int *pool, poolsize;

    for(i=nclients=0; i<MAX_CLIENT; i++)
        if(clients[i].state == CLSTATE_CONNECTED)
            nclients++;

    if(nclients <= 4)
    {
        pool = smallpool;
        poolsize = sizeof(smallpool) / sizeof(int) / 2;
    }
    else
    {
        pool = mappool;
        poolsize = sizeof(mappool) / sizeof(int) / 2;
    }

    tries = 2;
    while(tries--)
    {
        pick = prand() % poolsize;
        if(pool[pick * 2 + 0] != level_episode)
            break;
        if(pool[pick * 2 + 1] != level_map)
            break;
    }

    level_episode = pool[pick * 2 + 0];
    level_map = pool[pick * 2 + 1];
}

void server_newround(void)
{
    server_pickmap();
    server_clev(level_episode, level_map);
}

void server_filldummygs(void)
{
    int i;

    dummystate.maxmobj = mobjmax;
    for(i=0; i<=mobjmax; i++)
        dummystate.mobjs[i] = mobjs[i].info;

    for(i=0; i<nsectors; i++)
    {
        dummystate.sectorinfos[i].ceilheight = sectors[i].ceilheight;
        dummystate.sectorinfos[i].floorheight = sectors[i].floorheight;
        dummystate.sectorinfos[i].floortex = sectors[i].floortex ? sectors[i].floortex - lumps - flatstart : 0;
        dummystate.sectorinfos[i].special = sectors[i].special;
        dummystate.sectorinfos[i].light = sectors[i].light;
    }

    for(i=0; i<nsidedefs; i++)
    {
        dummystate.sideinfos[i].upper = sidedefs[i].upper ? sidedefs[i].upper - textures : -1;
        dummystate.sideinfos[i].mid = sidedefs[i].mid ? sidedefs[i].mid - textures : -1;
        dummystate.sideinfos[i].lower = sidedefs[i].lower ? sidedefs[i].lower - textures : -1;
    }
}
