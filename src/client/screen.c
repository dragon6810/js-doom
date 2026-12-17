#include "screen.h"

#include <emscripten.h>
#include <SDL.h>

#include "client.h"
#include "rand.h"
#include "round.h"

SDL_Renderer *renderer;
SDL_Texture *screenTexture;
uint32_t *pixels;

screen_t screens[NUM_SCR] = {};

bool palset = false;
uint32_t curpal[256];

bool wiping = false;
uint32_t *wipesrc = NULL;
int *wipey = NULL;
float wipetime = 0;

EMSCRIPTEN_KEEPALIVE
void screen_init(int width, int height)
{
    SDL_Window *window;

    screenwidth = width;
    screenheight = height;

    SDL_CreateWindowAndRenderer(screenwidth, screenheight, 0, &window, &renderer);

    screenTexture = SDL_CreateTexture(renderer,
                                      SDL_PIXELFORMAT_ARGB8888,
                                      SDL_TEXTUREACCESS_STREAMING,
                                      screenwidth, screenheight);

    pixels = (uint32_t*) malloc(screenwidth * screenheight * sizeof(uint32_t));
}

void screen_initscreens(void)
{
    float scale;

    scale = screenheight / 200.0;

    if(screens[SCR_LVL].pixels)
        free(screens[SCR_LVL].pixels);
    screens[SCR_LVL].w = screenwidth;
    screens[SCR_LVL].h = screenheight - 32.0 * scale;
    screens[SCR_LVL].x = screens[SCR_LVL].y = 0;
    screens[SCR_LVL].pixels = malloc(screens[SCR_LVL].w * screens[SCR_LVL].h * sizeof(uint8_t));

    if(screens[SCR_ST].pixels)
        free(screens[SCR_ST].pixels);
    screens[SCR_ST].w = screenwidth;
    screens[SCR_ST].h = 32.0 * scale;
    screens[SCR_ST].x = 0;
    screens[SCR_ST].y = screenheight - 32.0 * scale;
    screens[SCR_ST].pixels = malloc(screens[SCR_ST].w * screens[SCR_ST].h * sizeof(uint8_t));

    if(screens[SCR_MENU].pixels)
        free(screens[SCR_MENU].pixels);
    screens[SCR_MENU].w = screenwidth;
    screens[SCR_MENU].h = screenheight;
    screens[SCR_MENU].x = screens[SCR_MENU].y = 0;
    screens[SCR_MENU].pixels = malloc(screens[SCR_MENU].w * screens[SCR_MENU].h * sizeof(uint8_t));

    if(screens[SCR_INTERMISSION].pixels)
        free(screens[SCR_INTERMISSION].pixels);
    screens[SCR_INTERMISSION].w = screenwidth;
    screens[SCR_INTERMISSION].h = screenheight;
    screens[SCR_INTERMISSION].x = screens[SCR_INTERMISSION].y = 0;
    screens[SCR_INTERMISSION].pixels = malloc(screens[SCR_INTERMISSION].w * screens[SCR_INTERMISSION].h * sizeof(uint8_t));
}

static void screen_drawwipe(void)
{
    int x, y;

    int yoffs;

    for(x=0; x<screenwidth; x++)
    {
        yoffs = MAX(wipey[x / 2], 0) * screenheight / 200;
        for(y=yoffs; y<screenheight; y++)
            pixels[y * screenwidth + x] = wipesrc[(y - yoffs) * screenwidth + x];
    }
}

void screen_present(void)
{
    int i, x, y, src, dst;

    int startscr, stopscr;
    color_t *col;

    if(!palset)
        return;

    switch(curgs)
    {
    case CLGS_MAINMENU:
        startscr = SCR_MENU;
        stopscr = SCR_MENU + 1;
        break;
    case CLGS_CONNECTED:
        switch(roundphase)
        {
        case PHASE_PLAYING:
            startscr = SCR_LVL;
            stopscr = SCR_ST + 1;
            break;
        case PHASE_INTERMISSION:
            startscr = SCR_INTERMISSION;
            stopscr = SCR_INTERMISSION + 1;
            break;
        default:
            startscr = stopscr = -1;
            break;
        }
        break;
    default:
        startscr = stopscr = -1;
        break;
    }

    for(i=startscr; i<stopscr; i++)
    {
        for(y=src=0; y<screens[i].h; y++)
        {
            dst = (y + screens[i].y) * screenwidth + screens[i].x;
            for(x=0; x<screens[i].w; x++, src++, dst++)
                pixels[dst] = curpal[screens[i].pixels[src]];
        }
    }

    if(wiping)
        screen_drawwipe();

    SDL_UpdateTexture(screenTexture, NULL, pixels, screenwidth * sizeof(uint32_t));
    SDL_RenderCopy(renderer, screenTexture, NULL, NULL);
    SDL_RenderPresent(renderer);
}

void screen_setpal(color_t* pal)
{
    int i;

    palset = true;
    for(i=0; i<256; i++)
        curpal[i] = (int) pal[i].r << 16 | (int) pal[i].g << 8 | (int) pal[i].b;
}

void screen_wipe(void)
{
    int i;

    if(wipesrc)
        free(wipesrc);
    if(wipey)
        free(wipey);
    wipesrc = malloc(screenwidth * screenheight * sizeof(uint32_t));
    memcpy(wipesrc, pixels, screenwidth * screenheight * sizeof(uint32_t));
    wipey = malloc(screenwidth / 2 * sizeof(int));
    wipey[0] = -(mrand() & 15);
    for(i=1; i<screenwidth/2; i++)
        wipey[i] = CLAMP(wipey[i-1] + rand() % 3 - 1, -15, 0);

    wiping = true;
    wipetime = 0;
}

void screen_ticwipe(float ft)
{
    int i;

    bool done;

    if(!wiping)
        return;

    wipetime += ft;
    while(wiping && wipetime >= 1.0 / 35.0)
    {
        wipetime -= 1.0 / 35.0;
        done = true;
        for(i=0; i<screenwidth/2; i++)
        {
            if(wipey[i] < 0)
                wipey[i]++;
            else if(wipey[i] < 200)
                wipey[i] = MIN(wipey[i] + (wipey[i] < 16 ? wipey[i] + 1 : 8), 200);
            else
                continue;
            done = false;
        }
        wiping = !done;
    }

    if(!wiping)
    {
        free(wipesrc);
        free(wipey);
        wipesrc = NULL;
        wipey = NULL;
    }
}