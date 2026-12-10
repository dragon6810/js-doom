#include "menu.h"

#include <ctype.h>
#include <stdlib.h>
#include <string.h>

#include "client.h"
#include "draw.h"

#define NSKULLFRAMES 2
#define TEXTHEIGHT 7
#define LINEHEIGHT (TEXTHEIGHT + 2)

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

static int menu_getcharwidth(char c)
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

int menu_gettextwidth(const char* text)
{
    const char *c;

    int w;

    if(!text)
        return 0;

    for(c=text, w=0; *c; c++)
        w += menu_getcharwidth(*c);

    return w;
}

static int menu_nextline(const char* text, int width, int* linew)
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

        w += menu_getcharwidth(*c);
        if(width > 0 && w > width && brk)
        {
            *linew = brkw;
            return brk - text;
        }
    }

    *linew = w;
    return c - text;
}

static int menu_gettextlines(menuel_text_t* text)
{
    const char *c;

    int n, w;

    if(!text->text)
        return 0;

    for(c=text->text, n=0; *c; n++)
    {
        c += menu_nextline(c, text->width, &w);
        if(*c == ' ' || *c == '\n')
            c++;
    }

    return n;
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
    case MENUEL_TEXT:
        return menu_gettextlines(&menuel->text) * LINEHEIGHT;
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
    case MENUEL_TEXT:
        w = menuel->text.width;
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

static void menu_drawtextn(int x, int y, const char* text, int len, bool monospace)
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

void menu_drawtext(int x, int y, const char* text, bool monospace)
{
    if(!text)
        return;

    menu_drawtextn(x, y, text, strlen(text), monospace);
}

static void menu_drawwrapped(menuel_t* el, int top)
{
    const char *c;

    int len, w, x;

    if(!el->text.text)
        return;

    for(c=el->text.text; *c; top+=LINEHEIGHT)
    {
        len = menu_nextline(c, el->text.width, &w);

        switch(el->xalign)
        {
        case ALIGN_CENTER:
            x = el->x - w / 2;
            break;
        case ALIGN_RIGHT:
            x = el->x - w;
            break;
        default:
            x = el->x;
            break;
        }

        menu_drawtextn(x, top, c, len, false);

        c += len;
        if(*c == ' ' || *c == '\n')
            c++;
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
    case MENUEL_TEXT:
        menu_drawwrapped(el, top);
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
    char *text;
    int len;

    text = el->textbox.text;

    if(left)
        el->textbox.cursor--;
    if(right)
        el->textbox.cursor++;

    len = strlen(text);
    if(el->textbox.cursor < 0)
        el->textbox.cursor = 0;
    if(el->textbox.cursor > len)
        el->textbox.cursor = len;

    if(backspace && el->textbox.cursor)
    {
        memmove(text + el->textbox.cursor - 1, text + el->textbox.cursor, len - el->textbox.cursor + 1);
        el->textbox.cursor--;
        len--;
    }

    // text holds max + 1 chars
    if(textinputchar && len < el->textbox.max)
    {
        memmove(text + el->textbox.cursor + 1, text + el->textbox.cursor, len - el->textbox.cursor + 1);
        text[el->textbox.cursor] = textinputchar;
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