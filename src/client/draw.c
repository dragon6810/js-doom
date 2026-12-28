#include "draw.h"

#include <ctype.h>
#include <string.h>

#include "render.h"
#include "screen.h"

uint8_t transtbls[NUM_MC][256];
uint8_t inverted[256];
screen_t *drawscreen = NULL;
bool dofuzz = false;
unsigned int curfuzz = 0;

lumpinfo_t *textlumps[256] = {};

#define FUZZTABLE 50
#define FUZZOFF 1

int fuzzoffset[FUZZTABLE] =
{
    FUZZOFF,-FUZZOFF,FUZZOFF,-FUZZOFF,FUZZOFF,FUZZOFF,-FUZZOFF,
    FUZZOFF,FUZZOFF,-FUZZOFF,FUZZOFF,FUZZOFF,FUZZOFF,-FUZZOFF,
    FUZZOFF,FUZZOFF,FUZZOFF,-FUZZOFF,-FUZZOFF,-FUZZOFF,-FUZZOFF,
    FUZZOFF,-FUZZOFF,-FUZZOFF,FUZZOFF,FUZZOFF,FUZZOFF,FUZZOFF,-FUZZOFF,
    FUZZOFF,-FUZZOFF,FUZZOFF,FUZZOFF,-FUZZOFF,-FUZZOFF,FUZZOFF,
    FUZZOFF,-FUZZOFF,-FUZZOFF,-FUZZOFF,-FUZZOFF,FUZZOFF,FUZZOFF,
    FUZZOFF,FUZZOFF,-FUZZOFF,FUZZOFF,FUZZOFF,-FUZZOFF,FUZZOFF
};

static void draw_remaprange(uint8_t* tbl, int dst, int dstlen, int src, int srclen)
{
    int i;

    fixed_t index;
    fixed_t step; // floating would definetely do here but oh well

    step = fixeddiv(srclen << FIXEDSHIFT, dstlen << FIXEDSHIFT);

    for(i=dst, index=src<<FIXEDSHIFT; i<dst+dstlen; i++, index+=step)
        tbl[i] = index >> FIXEDSHIFT;
}

void draw_init(void)
{
    int i, j;

    char name[9];

    for(i=0; i<NUM_MC; i++)
        for(j=0; j<256; j++)
            transtbls[i][j] = j;

    // this is so brittle, i wish these were given in the wad
    draw_remaprange(transtbls[MC_YEL], 112, 16, 160, 8);
    draw_remaprange(transtbls[MC_RED], 112, 16, 176, 16);
    draw_remaprange(transtbls[MC_BLU], 112, 16, 196, 12);
    draw_remaprange(transtbls[MC_BRN], 112, 16, 64, 16);
    draw_remaprange(transtbls[MC_GRY], 112, 16, 96, 16);
    draw_remaprange(transtbls[MC_ROS], 112, 16, 16, 32);
    draw_remaprange(transtbls[MC_ORN], 112, 16, 212, 12);
    draw_remaprange(transtbls[MC_WHT], 112, 16, 80, 32);
    draw_remaprange(transtbls[MC_FRS], 112, 16, 152, 8);

    for(i=0; i<256; i++)
    {
        snprintf(name, 9, "STCFN%03d", i);
        textlumps[i] = wad_findlump(name, false);
    }

    textlumps['|'] = textlumps['y'];
    textlumps['y'] = NULL;
}

void draw_rect(uint8_t col, int x, int y, int w, int h)
{
    int ix, iy;

    int x1, y1, x2, y2;
    float scale;

    scale = (float)screenheight / 200.0f;
    x1 = (int)(x * scale);
    y1 = (int)(y * scale);
    x2 = (int)((x + w) * scale);
    y2 = (int)((y + h) * scale);

    if(x1 < 0)
        x1 = 0;
    if(y1 < 0)
        y1 = 0;
    if(x2 > drawscreen->w)
        x2 = drawscreen->w;
    if(y2 > drawscreen->h)
        y2 = drawscreen->h;
    
    if(x1 >= x2)
        return;
    if(y1 >= y2)
        return;

    for(ix=x1; ix<x2; ix++)
        for(iy=y1; iy<y2; iy++)
            drawscreen->pixels[(iy - drawscreen->y) * drawscreen->w + ix] = col;
}

void draw_scaledpic(pic_t* pic, uint8_t* trans, uint8_t* colmap, fixed_t x, fixed_t y)
{
    fixed_t s;
    fixed_t iscale, scale, texmid;
    post_t *post;
    int ix, y1, y2;
 
    x -= (fixed_t)pic->xoffs << FIXEDSHIFT;
    y -= (fixed_t)pic->yoffs << FIXEDSHIFT;
 
    scale = fixeddiv(screenheight << FIXEDSHIFT, 200 << FIXEDSHIFT);
    iscale = 0xFFFFFFFFu / (uint32_t) scale + 1;
 
    x = fixedmul(x, scale);
    y = fixedmul(y, scale);

    if(y >> FIXEDSHIFT >= drawscreen->h)
        return;
 
    if(y + (fixed_t)pic->h * scale <= 0)
        return;
    
    texmid = fixedmul((((screenheight >> 1) - drawscreen->y) << FIXEDSHIFT) - y, iscale);
 
    y1 = MAX(y >> FIXEDSHIFT, 0);
    y2 = drawscreen->h - 1;
 
    ix = x >> FIXEDSHIFT;
    if(ix < 0)
    {
        s = fixedmul(-x, iscale);
        ix = 0;
    }
    else
    {
        s = fixedmul(x & 0xFFFF, iscale);
    }
 
    for(; ix < drawscreen->w && (s >> FIXEDSHIFT) < pic->w; ix++, s += iscale)
    {
        post = (post_t*) ((uint8_t*) pic + pic->postoffs[s >> FIXEDSHIFT]);
        if(trans)
            draw_transpostcolumn(post, trans, colmap, ix, y1, y2, texmid, iscale, scale);
        else
            draw_postcolumn(post, colmap, ix, y1, y2, texmid, iscale, scale);
    }
}

static void draw_fuzzcolumn(int x, int y1, int y2)
{
    int y, dest;

    if(y1 < 1)
        y1 = 1;
    if(y2 > drawscreen->h - 2)
        y2 = drawscreen->h - 2;
    if(y2 < y1)
        return;

    for(y=y1, dest=y1*drawscreen->w+x; y<=y2; y++, dest+=drawscreen->w)
        drawscreen->pixels[dest] 
        = colormap->maps[6][drawscreen->pixels[dest + fuzzoffset[curfuzz++ % FUZZTABLE] * drawscreen->w]];
}

void draw_postcolumn(post_t* post, uint8_t* map, int x, int y1, int y2, fixed_t texmid, fixed_t iscale, fixed_t scale)
{
    int y;

    int screeny;
    fixed_t tfrac, startfrac, lenfrac, posttop, halfyfrac;
    fixed_t y1frac, y2frac;
    int dst;

    y1frac = y1 << FIXEDSHIFT;
    y2frac = y2 << FIXEDSHIFT;

    halfyfrac = screenheight << (FIXEDSHIFT - 1);

    while(post->ystart != 0xFF)
    {
        startfrac = (fixed_t) post->ystart << FIXEDSHIFT;
        lenfrac = (fixed_t) post->len << FIXEDSHIFT;

        posttop = fixedmul(startfrac - texmid, scale) + halfyfrac - (drawscreen->y << FIXEDSHIFT);
        if(posttop > y2frac)
            break;

        if(posttop < y1frac)
        {
            tfrac = fixedmul(y1frac - posttop, iscale);
            posttop = y1frac;
            y = posttop >> FIXEDSHIFT;
        }
        else
        {
            y = (posttop + FIXEDUNIT - 1) >> FIXEDSHIFT;
            tfrac = fixedmul((y << FIXEDSHIFT) - posttop, iscale);
        }

        if(dofuzz)
        {
            draw_fuzzcolumn(x, y, MIN(y2, y + (lenfrac - tfrac + iscale - 1) / iscale - 1));
        }
        else
        {
            for(dst=y*drawscreen->w+x; ; tfrac+=iscale, y++, dst+=drawscreen->w)
            {
                if(tfrac >= lenfrac || y > y2)
                    break;

                drawscreen->pixels[dst] = map[post->payload[tfrac >> FIXEDSHIFT]];
            }
        }

        post = (post_t*) (((uint8_t*) post) + sizeof(post_t) + post->len + 1);
    }
}

void draw_transpostcolumn(post_t* post, uint8_t* trans, uint8_t* map, int x, int y1, int y2, fixed_t texmid, fixed_t iscale, fixed_t scale)
{
    int y;

    fixed_t tfrac, startfrac, lenfrac, posttop, halfyfrac;
    fixed_t y1frac, y2frac;
    int dst;

    y1frac = y1 << FIXEDSHIFT;
    y2frac = y2 << FIXEDSHIFT;

    halfyfrac = screenheight << (FIXEDSHIFT - 1);

    while(post->ystart != 0xFF)
    {
        startfrac = (fixed_t) post->ystart << FIXEDSHIFT;
        lenfrac = (fixed_t) post->len << FIXEDSHIFT;

        posttop = fixedmul(startfrac - texmid, scale) + halfyfrac - (drawscreen->y << FIXEDSHIFT);
        if(posttop > y2frac)
            break;

        if(posttop < y1frac)
        {
            tfrac = fixedmul(y1frac - posttop, iscale);
            posttop = y1frac;
            y = posttop >> FIXEDSHIFT;
        }
        else
        {
            y = (posttop + FIXEDUNIT - 1) >> FIXEDSHIFT;
            tfrac = fixedmul((y << FIXEDSHIFT) - posttop, iscale);
        }

        for(dst=y*drawscreen->w+x; ; tfrac+=iscale, y++, dst+=drawscreen->w)
        {
            if(tfrac >= lenfrac || y > y2)
                break;

            drawscreen->pixels[dst] = map[trans[post->payload[tfrac >> FIXEDSHIFT]]];
        }

        post = (post_t*) (((uint8_t*) post) + sizeof(post_t) + post->len + 1);
    }
}

void draw_texcolumn(uint8_t* col, uint8_t* map, int x, int y1, int y2, fixed_t texmid, fixed_t iscale, fixed_t scale)
{
    int y;

    int dst;
    fixed_t tfrac;

    tfrac = texmid + fixedmul((y1 << FIXEDSHIFT) - (screenheight << (FIXEDSHIFT-1)), iscale);

    dst = (y1 - drawscreen->y) * drawscreen->w + x;
    for(y=y1; y<=y2; y++, tfrac+=iscale, dst+=drawscreen->w)
    {
        drawscreen->pixels[dst] = map[col[(tfrac >> FIXEDSHIFT) & 127]];
    }
}

void draw_invertrect(int x1, int y1, int x2, int y2)
{
    int x, y;
    float scale;

    scale = (float)screenheight / 200.0f;
    x1 = (int)(x1 * scale);
    y1 = (int)(y1 * scale);
    x2 = (int)(x2 * scale);
    y2 = (int)(y2 * scale);

    if(x1 < 0)
        x1 = 0;
    if(y1 < 0)
        y1 = 0;
    if(x2 >= drawscreen->w)
        x2 = drawscreen->w - 1;
    if(y2 >= drawscreen->h)
        y2 = drawscreen->h - 1;
    
    if(x1 >= x2)
        return;
    if(y1 >= y2)
        return;

    for(x=x1; x<x2; x++)
    {
        for(y=y1; y<y2; y++)
        {
            // TODO: use the currently active palette
            drawscreen->pixels[(y - drawscreen->y) * drawscreen->w + x]
                = invertedcolors[0][drawscreen->pixels[(y - drawscreen->y) * drawscreen->w + x]];
        }
    }
}

void draw_darkrect(int x1, int y1, int x2, int y2, uint8_t* map)
{
    int x, y;
    float scale;

    scale = (float)screenheight / 200.0f;
    x1 = (int)(x1 * scale);
    y1 = (int)(y1 * scale);
    x2 = (int)(x2 * scale);
    y2 = (int)(y2 * scale);

    if(x1 < 0)
        x1 = 0;
    if(y1 < 0)
        y1 = 0;
    if(x2 > drawscreen->w)
        x2 = drawscreen->w;
    if(y2 > drawscreen->h)
        y2 = drawscreen->h;
    
    if(x1 >= x2)
        return;
    if(y1 >= y2)
        return;

    for(x=x1; x<x2; x++)
    {
        for(y=y1; y<y2; y++)
        {
            drawscreen->pixels[(y - drawscreen->y) * drawscreen->w + x]
                = map[drawscreen->pixels[(y - drawscreen->y) * drawscreen->w + x]];
        }
    }
}

int draw_getcharwidth(char c)
{
trychar:
    if(!textlumps[c])
    {
        if(c >= 'a' && c <= 'z')
        {
            c = toupper(c);
            goto trychar;
        }
        if(c == ' ')
            return 8;
        return 0;
    }

    wad_cache(textlumps[c]);
    return ((pic_t*)textlumps[c]->cache)->w;
}

int draw_gettextwidth(const char* text)
{
    const char *c;

    int w;

    if(!text)
        return 0;

    for(c=text, w=0; *c; c++)
        w += draw_getcharwidth(*c);

    return w;
}

void draw_drawtextn(int x, int y, const char* text, int len, bool monospace)
{
    const char *c;

    char curc;

    for(c=text; c<text+len; c++)
    {
        curc = *c;
    trychar:
        if(!textlumps[curc])
        {
            if(curc >= 'a' && curc <= 'z')
            {
                curc = toupper(curc);
                goto trychar;
            }
            if(curc == ' ')
                x += 8;
            continue;
        }
        wad_cache(textlumps[curc]);
        draw_scaledpic(textlumps[curc]->cache, NULL, colormap->maps[0], x << FIXEDSHIFT, y << FIXEDSHIFT);
        if(monospace)
            x += 8;
        else
            x += ((pic_t*)textlumps[curc]->cache)->w;
    }
}

void draw_drawtext(int x, int y, const char* text, bool monospace)
{
    if(!text)
        return;

    draw_drawtextn(x, y, text, strlen(text), monospace);
}

static int draw_nextline(const char* text, int width, int* linew)
{
    const char *c, *brk;

    int w, brkw;

    brk = NULL;
    brkw = 0;
    for(c=text, w=0; *c && *c != '\n'; c++)
    {
        if(*c == ' ')
        {
            brk = c;
            brkw = w;
        }

        w += draw_getcharwidth(*c);
        if(width > 0 && w > width && brk)
        {
            *linew = brkw;
            return brk - text;
        }
    }

    *linew = w;
    return c - text;
}

static int draw_gettextlines(char* text, int width)
{
    const char *c;

    int n, w;

    if(!text)
        return 0;

    for(c=text, n=0; *c; n++)
    {
        c += draw_nextline(c, width, &w);
        if(*c == ' ' || *c == '\n')
            c++;
    }

    return n;
}

void draw_drawwrapped(char *text, align_e align, int xanchor, int width, int top)
{
    const char *c;

    int len, w, x;

    if(!text)
        return;

    for(c=text; *c; top+=LINEHEIGHT)
    {
        len = draw_nextline(c, width, &w);

        switch(align)
        {
        case ALIGN_CENTER:
            x = xanchor - w / 2;
            break;
        case ALIGN_RIGHT:
            x = xanchor - w;
            break;
        default:
            x = xanchor;
            break;
        }

        draw_drawtextn(x, top, c, len, false);

        c += len;
        if(*c == ' ' || *c == '\n')
            c++;
    }
}

int draw_nlines(const char* text, int width)
{
    return draw_gettextlines(text, width);
}

bool draw_candrawchar(char c)
{
    if(c >= 'a' && c <= 'z' && !textlumps[c])
        c = toupper(c);

    return c == ' ' || c == '\n' || textlumps[c] != NULL;
}
