#include <arpa/inet.h>
#include <poll.h>
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <sys/time.h>
#include <unistd.h>

#include "client.h"
#include "command.h"
#include "level.h"
#include "net.h"
#include "round.h"
#include "server.h"
#include "think.h"
#include "wad.h"

const char *authpass = NULL;

#define TICMICROSECONDS (1000000 / TICRATE)

static uint64_t nowmicro(void)
{
    struct timeval tv;
    gettimeofday(&tv, NULL);
    return (uint64_t)tv.tv_sec * 1000000 + (uint64_t)tv.tv_usec;
}

int ntics = 0;

static void readstdin(void)
{
    static char line[COMMAND_MAXCOMMAND+1];
    static int len = 0;
    static bool closed = false;

    struct pollfd pfd;
    char buf[256];
    int i, n;

    if(closed)
        return;

    pfd.fd = STDIN_FILENO;
    pfd.events = POLLIN;
    if(poll(&pfd, 1, 0) <= 0)
        return;

    n = read(STDIN_FILENO, buf, sizeof(buf));
    if(n <= 0)
    {
        closed = true;
        return;
    }

    for(i=0; i<n; i++)
    {
        if(buf[i] != '\n')
        {
            if(len < COMMAND_MAXCOMMAND)
                line[len++] = buf[i];
            continue;
        }

        line[len] = 0;
        if(len)
            command_parse(line, 2);
        len = 0;
    }
}

static void tic(void)
{
    readstdin();
    
    recvfromclients();

    switch(roundphase)
    {
    case PHASE_PLAYING:
        think(1.0 / TICRATE, (float) ntics / TICRATE);
        break;
    case PHASE_INTERMISSION:
        server_intermissionthink();
        break;
    default:
        break;
    }

    sendtoclients();

    ntics++;
    roundtics--;

    if(roundtics <= 0)
    {
        switch(roundphase)
        {
        case PHASE_PLAYING:
            server_finishround();
            break;
        case PHASE_INTERMISSION:
            server_newround();
            break;
        default:
            break;
        }
    }
}

int ep = -1, map = -1;

static void parseargs(int argc, char** argv)
{
    int i;

    for(i=0; i<argc; i++)
    {
        if((!strcasecmp(argv[i], "-i") || !strcasecmp(argv[i], "-iwad")) && i < argc-1)
        {
            wad_load(argv[i + 1]);
            i++;
        }
        else if((!strcasecmp(argv[i], "-w") || !strcasecmp(argv[i], "-warp")) && i < argc-2)
        {
            ep = argv[i+1][0] - '0';
            map = argv[i+2][0] - '0';
            i += 2;
            if(ep < 1 || ep > 4 || map < 1 || map > 9)
                ep = map = -1;
        }
        else if((!strcasecmp(argv[i], "-p") || !strcasecmp(argv[i], "-pass")) && i < argc-1)
        {
            authpass = strdup(argv[i+1]);
        }
    }
}

int main(int argc, char** argv)
{
    uint64_t nexttic, now;

    setvbuf(stdout, NULL, _IOLBF, 0);

    parseargs(argc - 1, argv + 1);

    if(!authpass)
    {
        printf("password not specified (use -pass)\n");
        return 1;
    }

    if(ep == -1 || map == -1)
    {
        server_pickmap();
        ep = level_episode;
        map = level_map;
    }

    net_init();
    player_init();

    nexttic = nowmicro();

    server_clev(ep, map);

    while (1)
    {
        now = nowmicro();

        while (now >= nexttic)
        {
            tic();
            nexttic += TICMICROSECONDS;
        }

        now = nowmicro();
        if (nexttic > now)
            usleep(nexttic - now);
    }

    return 0;
}
