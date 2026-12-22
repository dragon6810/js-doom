#ifndef _PREDICT_H
#define _PREDICT_H

#include <stdint.h>

#include "level.h"
#include "packets.h"
#include "player.h"

#define PRED_WINDOW 256

extern playercmd_t inputwindow[PRED_WINDOW];
extern gamestate_t oldgs;
extern gamestate_t newgs;
extern wpnst_t startwpn;

void snapentities(void);
// also interpolates the sectors, since standing on a lift depends on both
void predictplayer(float abstime);
// remembers the view height as it was after command seq
void saveviewheight(int seq);
void resetviewheight(void);
void interpsectors(float abstime);
void interpentities(float abstime);

#endif