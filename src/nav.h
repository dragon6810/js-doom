#ifndef _NAV_H
#define _NAV_H

#include "level.h"

// must stay the same because it's the size of a player
#define NAV_RESOLUTION 32

typedef struct nav_node_s nav_node_t;

typedef struct
{
    nav_node_t *to; // NULL if the link doesnt exist
    float distance;
} nav_link_t;

struct nav_node_s
{
    sector_t* sector; // NULL if this navnode doesnt exist
    nav_link_t links[8];
    int x, y;
    float floorz;
};

extern int nav_nnodes, nav_nlinks;
extern int nav_orgx, nav_orgy;
extern int nav_nodesx, nav_nodesy;
extern nav_node_t *nav_nodes;

void nav_build(void);
void nav_free(void);

#endif