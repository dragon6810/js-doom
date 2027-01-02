#include "nav.h"

#include <stdlib.h>
#include <string.h>

#include "level.h"

int nav_nnodes, nav_nlinks;

int nav_orgx = 0, nav_orgy = 0;
int nav_nodesx = 0, nav_nodesy = 0;
nav_node_t *nav_nodes = NULL;

static bool nav_spotinvalid;
static float nav_nodefloorheight;
static float nav_nodeceilheight;

static void nav_prune(void)
{
    int i, j, head, tail, ix, iy;
    int *queue;
    bool *reached;
    nav_node_t *node;

    queue = malloc(nav_nodesx * nav_nodesy * sizeof(int));
    reached = calloc(nav_nodesx * nav_nodesy, sizeof(bool));
    head = tail = 0;

    for(i=0; i<numdmstarts; i++)
    {
        ix = (dmstarts[i].x - nav_orgx) / NAV_RESOLUTION;
        iy = (dmstarts[i].y - nav_orgy) / NAV_RESOLUTION;
        j = iy * nav_nodesx + ix;
        if(!nav_nodes[j].sector || reached[j])
            continue;
        reached[j] = true;
        queue[tail++] = j;
    }

    while(head < tail)
    {
        node = &nav_nodes[queue[head++]];
        for(i=0; i<8; i++)
        {
            if(!node->links[i].to)
                continue;
            j = node->links[i].to - nav_nodes;
            if(reached[j])
                continue;
            reached[j] = true;
            queue[tail++] = j;
        }
    }

    for(i=0; i<nav_nodesx*nav_nodesy; i++)
    {
        if(!nav_nodes[i].sector || reached[i])
            continue;
        for(j=0; j<8; j++)
            if(nav_nodes[i].links[j].to)
                nav_nlinks--;
        memset(&nav_nodes[i], 0, sizeof(nav_node_t));
        nav_nnodes--;
    }

    free(queue);
    free(reached);
}

static void nav_nodelinecol(linedef_t* line)
{
    if(nav_spotinvalid)
        return;

    if(line->flags & LINEDEF_BLOCKALL)
    {
        nav_spotinvalid = true;
        return;
    }

    if(!line->back || !line->back->sector || !line->front || !line->front->sector)
    {
        nav_spotinvalid = true;
        return;
    }

    nav_nodefloorheight = MAX(nav_nodefloorheight, line->back->sector->floorheight);
    nav_nodefloorheight = MAX(nav_nodefloorheight, line->front->sector->floorheight);
    nav_nodeceilheight = MIN(nav_nodeceilheight, line->back->sector->ceilheight);
    nav_nodeceilheight = MIN(nav_nodeceilheight, line->front->sector->ceilheight);
}

static void nav_nodemobjcol(object_t* obj)
{
    if(nav_spotinvalid)
        return;

    if(!(obj->info.flags & MF_SOLID) || (obj->info.flags & MF_SHOOTABLE))
        return;

    nav_spotinvalid = true;
}

static bool nav_checkspot(int x, int y)
{
    sector_t *sector;

    sector = level_getpointssector(x, y)->sector;
    nav_spotinvalid = false;
    nav_nodefloorheight = sector->floorheight;
    nav_nodeceilheight = sector->ceilheight;
    level_thingcollisions(x, y, mobjinfo[MT_PLAYER].radius, nav_nodelinecol, nav_nodemobjcol);

    return !nav_spotinvalid && nav_nodeceilheight - nav_nodefloorheight >= mobjinfo[MT_PLAYER].height;
}

static void nav_buildnodelinks(int ix, int iy)
{
    int i;

    nav_node_t *node;
    sector_t *sector;
    int centerx, centery;
    float thisfloor, thisceil;

    if(ix < 0 || iy < 0 || ix >= nav_nodesx || iy >= nav_nodesy)
        return;
    
    node = &nav_nodes[iy * nav_nodesx + ix];

    if(!node->sector)
        return;

    for(i=0; i<4; i++)
        node->links[i].distance = NAV_RESOLUTION;
    for(; i<8; i++)
        node->links[i].distance = NAV_RESOLUTION * sqrt(2);
    
    if(ix < nav_nodesx - 1)
        node->links[0].to = &nav_nodes[(iy + 0) * nav_nodesx + (ix + 1)];
    if(iy < nav_nodesy - 1)
        node->links[1].to = &nav_nodes[(iy + 1) * nav_nodesx + (ix + 0)];
    if(ix > 0)
        node->links[2].to = &nav_nodes[(iy + 0) * nav_nodesx + (ix - 1)];
    if(iy > 0)
        node->links[3].to = &nav_nodes[(iy - 1) * nav_nodesx + (ix + 0)];
    if(ix < nav_nodesx - 1 && iy < nav_nodesy - 1)
        node->links[4].to = &nav_nodes[(iy + 1) * nav_nodesx + (ix + 1)];
    if(ix > 0 && iy < nav_nodesy - 1)
        node->links[5].to = &nav_nodes[(iy + 1) * nav_nodesx + (ix - 1)];
    if(ix > 0 && iy > 0)
        node->links[6].to = &nav_nodes[(iy - 1) * nav_nodesx + (ix - 1)];
    if(ix < nav_nodesx - 1 && iy > 0)
        node->links[7].to = &nav_nodes[(iy - 1) * nav_nodesx + (ix + 1)];

    centerx = nav_orgx + ix * NAV_RESOLUTION;
    centery = nav_orgy + iy * NAV_RESOLUTION;
    
    nav_checkspot(centerx, centery);
    thisfloor = nav_nodefloorheight;
    thisceil = nav_nodeceilheight;

    for(i=0; i<8; i++)
    {
        if(!node->links[i].to || !node->links[i].to->sector)
        {
            node->links[i].to = NULL;
            continue;
        }
        
        if(!node->links[i].to || !node->links[i].to->sector
        || !nav_checkspot((node->x + node->links[i].to->x) / 2, (node->y + node->links[i].to->y) / 2)
        || !nav_checkspot(node->links[i].to->x, node->links[i].to->y))
        {
            node->links[i].to = NULL;
            continue;
        }

        if(nav_nodefloorheight - thisfloor > 24)
        {
            node->links[i].to = NULL;
            continue;
        }

        if(MIN(nav_nodeceilheight, thisceil) - MAX(nav_nodefloorheight, thisfloor) < mobjinfo[MT_PLAYER].height)
        {
            node->links[i].to = NULL;
            continue;
        }

        nav_nlinks++;
    }
}

static bool nav_buildnode(int ix, int iy)
{
    int i;

    int centerx, centery;
    nav_node_t *node;

    if(ix < 0 || iy < 0 || ix >= nav_nodesx || iy >= nav_nodesy)
        return false;
    
    node = &nav_nodes[iy * nav_nodesx + ix];
    if(node->sector)
        return false;
    
    centerx = nav_orgx + ix * NAV_RESOLUTION;
    centery = nav_orgy + iy * NAV_RESOLUTION;
    
    if(!nav_checkspot(centerx, centery))
        return false;
    
    node->sector = level_getpointssector(centerx, centery)->sector;

    node->x = centerx;
    node->y = centery;

    node->floorz = nav_nodefloorheight;

    nav_nnodes++;
    return true;
}

static void nav_floodnodes(void)
{
    int i, head, tail, ix, iy;
    int *queue;

    queue = malloc(nav_nodesx * nav_nodesy * sizeof(int));
    head = tail = 0;

    for(i=0; i<numdmstarts; i++)
    {
        ix = (dmstarts[i].x - nav_orgx) / NAV_RESOLUTION;
        iy = (dmstarts[i].y - nav_orgy) / NAV_RESOLUTION;
        if(nav_buildnode(ix, iy))
            queue[tail++] = iy * nav_nodesx + ix;
    }

    while(head < tail)
    {
        ix = queue[head] % nav_nodesx;
        iy = queue[head++] / nav_nodesx;
        for(i=0; i<9; i++)
            if(nav_buildnode(ix + i % 3 - 1, iy + i / 3 - 1))
                queue[tail++] = (iy + i / 3 - 1) * nav_nodesx + (ix + i % 3 - 1);
    }

    free(queue);
}

void nav_build(void)
{
    int i;

    int minx, miny, maxx, maxy;
    int ix, iy;

    nav_nnodes = nav_nlinks = 0;
    
    minx = MIN(nodes[nnodes-1].bbox[0][2], nodes[nnodes-1].bbox[1][2]);
    miny = MIN(nodes[nnodes-1].bbox[0][1], nodes[nnodes-1].bbox[1][1]);
    maxx = MAX(nodes[nnodes-1].bbox[0][3], nodes[nnodes-1].bbox[1][3]);
    maxy = MAX(nodes[nnodes-1].bbox[0][0], nodes[nnodes-1].bbox[1][0]);

    nav_orgx = minx & ~(NAV_RESOLUTION-1);
    nav_orgy = miny & ~(NAV_RESOLUTION-1);
    nav_nodesx = (maxx - minx + 1 + NAV_RESOLUTION) / NAV_RESOLUTION;
    nav_nodesy = (maxy - miny + 1 + NAV_RESOLUTION) / NAV_RESOLUTION;

    nav_nodes = calloc(nav_nodesx * nav_nodesy, sizeof(nav_node_t));

    nav_floodnodes();

    for(ix=0; ix<nav_nodesx; ix++)
        for(iy=0; iy<nav_nodesy; iy++)
            nav_buildnodelinks(ix, iy);

    nav_prune();

    printf("%d navigation nodes, %d links\n", nav_nnodes, nav_nlinks);
}

void nav_free(void)
{
    free(nav_nodes);
    nav_nodes = NULL;
    nav_orgx = nav_orgy = nav_nodesx = nav_nodesy = nav_nnodes = nav_nlinks = 0;
}