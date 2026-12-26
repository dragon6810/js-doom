#include "menu.h"

#include <ctype.h>
#include <stdlib.h>
#include <string.h>

#include "client.h"
#include "input.h"
#include "snd.h"

#define NSKULLFRAMES 2

lumpinfo_t *skullframes[NSKULLFRAMES] = {};
lumpinfo_t *textboxbg[3] = {};
lumpinfo_t *slidepic = NULL;
lumpinfo_t *slidebg[3] = {};

menu_t *curmenu = NULL;

static bool menu_isselectable(menuel_e el)
{
    switch(el)
    {
    case MENUEL_BUTTON:
    case MENUEL_TEXTBOX:
    case MENUEL_SLIDER:
        return true;
    default:
        return false;
    }
}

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

    textboxbg[0] = wad_findlump("M_LSLEFT", true);
    textboxbg[1] = wad_findlump("M_LSCNTR", true);
    textboxbg[2] = wad_findlump("M_LSRGHT", true);

    slidepic = wad_findlump("M_THERMO", true);
    slidebg[0] = wad_findlump("M_THERML", true);
    slidebg[1] = wad_findlump("M_THERMM", true);
    slidebg[2] = wad_findlump("M_THERMR", true);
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
        return draw_gettextwidth(btn->text);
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
        return draw_nlines(menuel->text.text, menuel->text.width) * LINEHEIGHT;
    case MENUEL_PIC:
        wad_cache(menuel->pic.lump);
        return menuel->pic.lump ? ((pic_t*) menuel->pic.lump->cache)->h : 0;
    case MENUEL_SLIDER:
        return 13;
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
    case MENUEL_PIC:
        wad_cache(menuel->pic.lump);
        w = menuel->pic.lump ? ((pic_t*) menuel->pic.lump->cache)->w : 0;
        break;
    case MENUEL_SLIDER:
        w = 8 * (menuel->slider.max + 3);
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

        draw_drawtext(left, top, el->button.text, false);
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

        draw_drawtext(left + 1, top + 4, el->textbox.text, true);
        if(menu->selection == el - menu->els /* && ~((int) ((time - menu->timeofselection) * 2)) & 1*/)
            menu_drawcursor(left + 1 + el->textbox.cursor * 8, top + 4, el->textbox.cursor < el->textbox.max ? 8 : 1, 7);
        break;
    case MENUEL_TEXT:
        draw_drawwrapped(el->text.text, el->xalign, el->x, el->text.width, el->y);
        break;
    case MENUEL_PIC:
        if(!el->pic.lump)
            break;
        wad_cache(el->pic.lump);
        x = left + ((pic_t*) el->pic.lump->cache)->xoffs;
        y = top + ((pic_t*) el->pic.lump->cache)->yoffs;
        draw_scaledpic((pic_t*)el->pic.lump->cache, NULL, colormap->maps[0], x << FIXEDSHIFT, y << FIXEDSHIFT);
        break;
    case MENUEL_SLIDER:
        x = left;
        if(slidebg[0])
        {
            wad_cache(slidebg[0]);
            y = top + ((pic_t*) slidebg[0]->cache)->yoffs;
            draw_scaledpic(slidebg[0]->cache, NULL, colormap->maps[0],
                (x + ((pic_t*) slidebg[1]->cache)->xoffs) << FIXEDSHIFT, y << FIXEDSHIFT);
        }
        x += 8;
        if(slidebg[1])
        {
            wad_cache(slidebg[1]);
            y = top + ((pic_t*) slidebg[1]->cache)->yoffs;
            for(i=0; i<el->slider.max+1; i++, x+=8)
                draw_scaledpic(slidebg[1]->cache, NULL, colormap->maps[0], 
                    (x + ((pic_t*) slidebg[1]->cache)->xoffs) << FIXEDSHIFT, y << FIXEDSHIFT);
        }
        if(slidebg[2])
        {
            wad_cache(slidebg[2]);
            y = top + ((pic_t*) slidebg[2]->cache)->yoffs;
            draw_scaledpic(slidebg[2]->cache, NULL, colormap->maps[0],
                (x + ((pic_t*) slidebg[2]->cache)->xoffs) << FIXEDSHIFT, y << FIXEDSHIFT);
        }
        if(slidepic)
        {
            wad_cache(slidepic);
            x = left + 8 + *el->slider.value * 8;
            draw_scaledpic(slidepic->cache, NULL, colormap->maps[0],
                (x + ((pic_t*) slidepic->cache)->xoffs) << FIXEDSHIFT, y << FIXEDSHIFT);
        }
        break;
    default:
        break;
    }
}

static int menu_getleftmost(menu_t* menu)
{
    int i;

    int left, leftmost;

    if(!menu || !menu->nels)
        return 0;

    for(i=0; i<menu->nels; i++)
    {
        left = menu_getelleft(&menu->els[i]);
        if(!i || left < leftmost)
            leftmost = left;
    }

    return leftmost;
}

void menu_draw(menu_t* menu, float time)
{
    int i;

    int curfame;
    int skullframe, skullx, skully;
    pic_t *skullpic;

    if(!menu)
        return;

    if(menu->darken)
    {
        draw_darkrect(0, 0, 320, 200, colormap->maps[16]);
    }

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
        skullpic = (pic_t*) skullframes[skullframe]->cache;
        skully = menu->els[i].y + menu_getelheight(&menu->els[i]) / 2 - skullpic->h + skullpic->yoffs;
        skullx = menu_getleftmost(menu) - 12 - skullpic->w + skullpic->xoffs;
        draw_scaledpic(skullframes[skullframe]->cache, NULL, colormap->maps[0], skullx << FIXEDSHIFT, skully << FIXEDSHIFT);
    }
}

static void menu_textboxinput(menuel_t* el)
{
    char *text;
    int len;
    
    text = el->textbox.text;

    if(input_typechar == TYPECHAR_LEFT)
        el->textbox.cursor--;
    if(input_typechar == TYPECHAR_RIGHT)
        el->textbox.cursor++;

    len = strlen(text);
    if(el->textbox.cursor < 0)
        el->textbox.cursor = 0;
    if(el->textbox.cursor > len)
        el->textbox.cursor = len;

    if(input_typechar == '\b' && el->textbox.cursor)
    {
        memmove(text + el->textbox.cursor - 1, text + el->textbox.cursor, len - el->textbox.cursor + 1);
        el->textbox.cursor--;
        len--;
    }

    // text holds max + 1 chars
    if(input_typechar >= ' ' && len < el->textbox.max)
    {
        memmove(text + el->textbox.cursor + 1, text + el->textbox.cursor, len - el->textbox.cursor + 1);
        text[el->textbox.cursor] = input_typechar;
        el->textbox.cursor++;
    }
}

static void menu_sliderinput(menuel_t* el)
{
    int val;

    if(!el || el->type != MENUEL_SLIDER)
        return;

    val = *el->slider.value;
    if(input_typechar == TYPECHAR_LEFT)
        val--;
    if(input_typechar == TYPECHAR_RIGHT)
        val++;
    val = CLAMP(val, 0, el->slider.max);
    if(val == *el->slider.value)
        return;

    *el->slider.value = val;
    snd_playsoundlocal(sfx_stnmov);
    if(el->slider.onchange)
        el->slider.onchange();
}

static void menu_movesel(menu_t* menu, int dir, float time)
{
    int i;

    if(dir != -1 && dir != 1)
        return;
    if(!menu->nels)
        return;
    for(i=0; i<menu->nels; i++)
        if(menu_isselectable(menu->els[i].type))
            break;
    if(i >= menu->nels)
        return;

    if(menu->selection == -1)
    {
        menu->selection = 0;
        dir = 1;
    }
    else 
        menu->selection = (menu->selection + dir + menu->nels) % menu->nels;
    
    while(!menu_isselectable(menu->els[menu->selection].type))
        menu->selection = (menu->selection + dir + menu->nels) % menu->nels;
    
    menu->timeofselection = time;
    snd_playsoundlocal(sfx_pstop);
}

void menu_input(menu_t* menu, float time)
{
    if(!menu)
        return;

    if(input_typechar == TYPECHAR_ESC && !menu->lockescape)
    {
        curmenu = menu->parent;
        if(!curmenu)
            snd_playsoundlocal(sfx_swtchx);
        else
            snd_playsoundlocal(sfx_swtchn);
        return;
    }

    if(input_typechar == '\t' || input_typechar == TYPECHAR_DOWN)
        menu_movesel(menu, 1, time);
    else if(input_typechar == TYPECHAR_UP)
        menu_movesel(menu, -1, time);

    if(menu->selection >= 0
    && (input_typechar == ' ' || input_typechar == '\n')
    && menu->els[menu->selection].type == MENUEL_BUTTON 
    && menu->els[menu->selection].button.callback)
    {
        menu->els[menu->selection].button.callback();
        snd_playsoundlocal(sfx_pistol);
    }

    if(menu->selection >= 0 && menu->els[menu->selection].type == MENUEL_TEXTBOX)
        menu_textboxinput(&menu->els[menu->selection]);
    if(menu->selection >= 0 && menu->els[menu->selection].type == MENUEL_SLIDER)
        menu_sliderinput(&menu->els[menu->selection]);
}