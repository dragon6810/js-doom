#ifndef _CONNECTION_H
#define _CONNECTION_H

#include <stdbool.h>
#include <stdint.h>

#include "netchan.h"
#include "packets.h"

#define CONNECTION_LOG_LEN 64

typedef enum
{
    CLSTATE_DC=0,
    CLSTATE_SHAKING,
    CLSTATE_CONNECTED,
} clstate_e;

typedef struct
{
    netchan_t chan;
    clstate_e state;
    int32_t clientid;
    int32_t edict;
    double shaketimer;
} conn_t;

extern conn_t serverconn;
extern float lastrecvtime;
extern char connection_log[CONNECTION_LOG_LEN];
extern bool connectionfailed;

// resets connection state, call before connectToGame
void beginconnection(void);
// disconnects and goes back to the title screen
void leaveserver(void);
void recvfromserver(float clocktime);
void sendtoserver(void);

#endif
