#include "anim.h"

#include <stdlib.h>

#define ANIMSPEED (8.0 / 35.0)

typedef struct
{
    const char *start, *end;
} animdef_t;

typedef struct
{
    int base, n;
} anim_t;

static const animdef_t animdefs[] =
{
    { "BLODGR1", "BLODGR4" },
    { "SLADRIP1", "SLADRIP3" },
    { "BLODRIP1", "BLODRIP4" },
    { "FIREWALA", "FIREWALL" },
    { "GSTFONT1", "GSTFONT3" },
    { "FIRELAV3", "FIRELAVA" },
    { "FIREMAG1", "FIREMAG3" },
    { "FIREBLU1", "FIREBLU2" },
    { "ROCKRED1", "ROCKRED3" },
    { "BFALL1", "BFALL4" },
    { "SFALL1", "SFALL4" },
    { "WFALL1", "WFALL4" },
    { "DBRAIN1", "DBRAIN4" },
};

#define NANIMDEFS (sizeof(animdefs) / sizeof(animdefs[0]))

static anim_t anims[NANIMDEFS];
static int nanims = 0;

static texture_t **translation = NULL;
static texture_t *builtfor = NULL;
static int builtcount = 0;

static float animtime = 0;
static int animstep = 0;

static void anim_update(void)
{
    int i, j;

    for(i=0; i<nanims; i++)
        for(j=0; j<anims[i].n; j++)
            translation[anims[i].base + j] = &textures[anims[i].base + (animstep + j) % anims[i].n];
}

static void anim_build(void)
{
    int i;

    texture_t *start, *end;

    free(translation);
    translation = malloc(ntextures * sizeof(texture_t*));
    for(i=0; i<ntextures; i++)
        translation[i] = &textures[i];

    nanims = 0;
    for(i=0; i<NANIMDEFS; i++)
    {
        start = tex_find(animdefs[i].start);
        end = tex_find(animdefs[i].end);
        if(!start || !end || end < start)
            continue;

        anims[nanims].base = start - textures;
        anims[nanims].n = end - start + 1;
        nanims++;
    }

    builtfor = textures;
    builtcount = ntextures;
    anim_update();
}

void anim_tick(float ft)
{
    if(builtfor != textures || builtcount != ntextures)
        anim_build();

    animtime += ft;
    if(animtime < ANIMSPEED)
        return;

    while(animtime >= ANIMSPEED)
    {
        animtime -= ANIMSPEED;
        animstep++;
    }

    anim_update();
}

texture_t* anim_tex(texture_t* tex)
{
    if(!tex || builtfor != textures || builtcount != ntextures)
        return tex;

    return translation[tex - textures];
}
