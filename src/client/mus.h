#ifndef _MUS_H
#define _MUS_H

#include <stdint.h>

#include "wad.h"

void mus_init(void);
void mus_startlmp(lumpinfo_t* lump);
void mus_start(int episode, int map);
void mus_mixbuf(int32_t *lbuf, int32_t *rbuf, int n);

#endif
