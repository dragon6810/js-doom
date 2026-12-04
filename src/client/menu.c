#include "menu.h"

#include <ctype.h>
#include <stdlib.h>
#include <string.h>

#include "client.h"
#include "draw.h"

#define NSKULLFRAMES 2
#define TEXTHEIGHT 7

lumpinfo_t *skullframes[NSKULLFRAMES] = {};
lumpinfo_t *textlumps[256] = {};
lumpinfo_t *textboxbg[3] = {};

void menu_init(void)
{
    int i;

    char name[9];

    strcpy(name, "M_SKULL ");
    for(i=0; i<NSKULLFRAMES; i++)
    {
        name[7] = i + '1';
        skullframes[i] = wad_findlump(name, true);
    }

    for(i=0; i<256; i++)
    {
        snprintf(name, 9, "STCFN%03d", i);
        textlumps[i] = wad_findlump(name, false);
    }

    textboxbg[0] = wad_findlump("M_LSLEFT", true);
    textboxbg[1] = wad_findlump("M_LSCNTR", true);
    textboxbg[2] = wad_findlump("M_LSRGHT", true);
}

static int menu_gettextwidth(const char* text)
{
    const char *c;
    
    int w;
    char curc;

    if(!text)
        return 0;

    for(c=text, w=0; *c; c++)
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
                w += 8;
            continue;
        }

        wad_cache(textlumps[curc]);
        w += ((pic_t*)textlumps[curc]->cache)->w;
    }

    return w;
}

static int menu_getbtnheight(menuel_button_t* btn)
{
    if(btn->lump)
    {
        wad_cache(btn->lump);
        return ((pic_t*)btn->lump->cache)->h;
    }
    
    return TEXTHEIGHT;
}

static int menu_getbtnwidth(menuel_button_t* btn)
{
    if(btn->lump)
    {
        wad_cache(btn->lump);
        return ((pic_t*)btn->lump->cache)->w;
    }
    else
        return menu_gettextwidth(btn->text);
}

static int menu_getelheight(menuel_t* menuel)
{
    switch(menuel->type)
    {
    case MENUEL_BUTTON:
        return menu_getbtnheight(&menuel->button);
    case MENUEL_TEXTBOX:
        return 14;
    default:
        return 0;
    }
}

static int menu_getelleft(menuel_t* menuel)
{
    int w;

    switch(menuel->type)
    {
    case MENUEL_BUTTON:
        w = menu_getbtnwidth(&menuel->button);
        break;
    case MENUEL_TEXTBOX:
        w = 8 * menuel->textbox.max;
        break;
    default:
        w = 0;
        break;
    }

    switch(menuel->xalign)
    {
    case ALIGN_CENTER:
        return menuel->x - w / 2;
    case ALIGN_RIGHT:
        return menuel->x - w;
    default:
        return menuel->x;
    }
}

static void menu_drawtext(int x, int y, const char* text, bool monospace)
{
    const char *c;

    char curc;

    if(!text)
        return;

    for(c=text; *c; c++)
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

static void menu_drawcursor(int x, int y, int w, int h)
{
    draw_invertrect(x, y, x + w, y + h);
}

static void menu_drawel(menu_t* menu, float time, menuel_t* el)
{
    int i;

    int left, top;
    int x, y;

    left = menu_getelleft(el);
    top = el->y - ceilf(menu_getelheight(el) / 2.0);

    switch(el->type)
    {
    case MENUEL_BUTTON:
        if(el->button.lump)
        {
            pic_t *pic;
            wad_cache(el->button.lump);
            pic = (pic_t*)el->button.lump->cache;
            draw_scaledpic(el->button.lump->cache, NULL, colormap->maps[0], (left + pic->xoffs) << FIXEDSHIFT, (top + pic->yoffs) << FIXEDSHIFT);
            break;
        }

        menu_drawtext(left, top, el->button.text, false);
        break;
    case MENUEL_TEXTBOX:
        x = left;
        if(textboxbg[0])
        {
            wad_cache(textboxbg[0]);
            y = top + ((pic_t*) textboxbg[0]->cache)->yoffs;
            draw_scaledpic(textboxbg[0]->cache, NULL, colormap->maps[0], x << FIXEDSHIFT, y << FIXEDSHIFT);
        }
        x += 8;
        if(textboxbg[1])
        {
            wad_cache(textboxbg[1]);
            y = top + ((pic_t*) textboxbg[1]->cache)->yoffs;
            for(i=0; i<el->textbox.max-1; i++, x+=8)
                draw_scaledpic(textboxbg[1]->cache, NULL, colormap->maps[0], x << FIXEDSHIFT, y << FIXEDSHIFT);
        }
        if(textboxbg[2])
        {
            wad_cache(textboxbg[2]);
            y = top + ((pic_t*) textboxbg[2]->cache)->yoffs;
            draw_scaledpic(textboxbg[2]->cache, NULL, colormap->maps[0], x << FIXEDSHIFT, y << FIXEDSHIFT);
        }

        menu_drawtext(left + 1, top + 4, el->textbox.text, true);
        if(menu->selection == el - menu->els /* && ~((int) ((time - menu->timeofselection) * 2)) & 1*/)
            menu_drawcursor(left + 1 + el->textbox.cursor * 8, top + 4, el->textbox.cursor < el->textbox.max ? 8 : 1, 7);
        break;
    default:
        break;
    }
}

void menu_draw(menu_t* menu, float time)
{
    int i;

    int curfame;
    int skullframe, skullx, skully;

    for(i=0; i<menu->nels; i++)
    {
        menu_drawel(menu, time, &menu->els[i]);
        if(i != menu->selection)
        {
            if(menu->els[i].type == MENUEL_TEXTBOX)
                menu->els[i].textbox.cursor = 0;
            continue;
        }

        skullframe = time * 35.0 / 8.0;
        skullframe &= 1;

        wad_cache(skullframes[skullframe]);
        {
            pic_t *skulpic = (pic_t*)skullframes[skullframe]->cache;
            skully = menu->els[i].y + menu_getelheight(&menu->els[i]) / 2 - skulpic->h + skulpic->yoffs;
            skullx = menu_getelleft(&menu->els[i]) - 12 - skulpic->w + skulpic->xoffs;
            draw_scaledpic(skullframes[skullframe]->cache, NULL, colormap->maps[0], skullx << FIXEDSHIFT, skully << FIXEDSHIFT);
        }
    }
}

static void menu_textboxinput(menuel_t* el, bool left, bool right, bool backspace)
{
    char *newstr;

    if(left)
        el->textbox.cursor--;
    if(right)
        el->textbox.cursor++;

    if(el->textbox.cursor < 0)
        el->textbox.cursor = 0;
    if(el->textbox.cursor > strlen(el->textbox.text))
        el->textbox.cursor = strlen(el->textbox.text);

    if(backspace && el->textbox.cursor)
    {
        newstr = malloc(strlen(el->textbox.text));
        memcpy(newstr, el->textbox.text, el->textbox.cursor - 1);
        memcpy(newstr + el->textbox.cursor - 1, el->textbox.text + el->textbox.cursor, strlen(el->textbox.text) - (el->textbox.cursor));
        newstr[strlen(el->textbox.text) - 1] = 0;
        memcpy(el->textbox.text, newstr, strlen(newstr) + 1);
        free(newstr);
        el->textbox.cursor--;
    }

    if(textinputchar && strlen(el->textbox.text) < el->textbox.max)
    {
        newstr = malloc(strlen(el->textbox.text + 1));
        memcpy(newstr, el->textbox.text, el->textbox.cursor);
        newstr[el->textbox.cursor] = textinputchar;
        memcpy(newstr + el->textbox.cursor + 1, el->textbox.text + el->textbox.cursor, strlen(el->textbox.text) - el->textbox.cursor);
        newstr[strlen(el->textbox.text) + 1] = 0;
        memcpy(el->textbox.text, newstr, strlen(newstr) + 1);
        free(newstr);
        el->textbox.cursor++;
    }
}

void menu_input(menu_t* menu, float time, bool select, bool press, bool left, bool right, bool backspace)
{
    if(select)
    {
        menu->timeofselection = time;
        menu->selection++;
    }
    menu->selection %= menu->nels;

    if(press && menu->els[menu->selection].type == MENUEL_BUTTON && menu->els[menu->selection].button.callback)
        menu->els[menu->selection].button.callback();

    if(menu->els[menu->selection].type == MENUEL_TEXTBOX)
        menu_textboxinput(&menu->els[menu->selection], left, right, backspace);
}