#include "menu.h"

#include <ctype.h>
#include <stdio.h>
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
    case MENUEL_BIND:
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
    case MENUEL_BIND:
        return TEXTHEIGHT;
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
        w = 8 * menuel->textbox.width;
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
    case MENUEL_BIND:
        w = 160;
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
    input_button_e key;
    const char *str;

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
            for(i=0; i<el->textbox.width-1; i++, x+=8)
                draw_scaledpic(textboxbg[1]->cache, NULL, colormap->maps[0], x << FIXEDSHIFT, y << FIXEDSHIFT);
        }
        if(textboxbg[2])
        {
            wad_cache(textboxbg[2]);
            y = top + ((pic_t*) textboxbg[2]->cache)->yoffs;
            draw_scaledpic(textboxbg[2]->cache, NULL, colormap->maps[0], x << FIXEDSHIFT, y << FIXEDSHIFT);
        }

        textinput_draw(&el->textbox, left + 1, top + 4, menu->selection == el - menu->els);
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
    case MENUEL_BIND:
        key = input_findbind(el->bind.cmd);
        if(el == menu->bindel)
            str = "press a key";
        else if(key == SDL_SCANCODE_UNKNOWN)
            str = "---";
        else
            str = input_getbtnname(key);

        draw_drawtext(left, top, el->bind.name, false);
        draw_drawtext(left + 160 - draw_gettextwidth(str), top, str, false);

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

static void menu_drawpages(menu_t* menu, float time)
{
    int nudge;
    char str[32];

    nudge = (int) (time * 2.0) & 1;

    if(menu->prev)
    {
        snprintf(str, sizeof(str), "< %s", menu->prev->name ? menu->prev->name : "");
        draw_drawtext(16 - nudge, drawscreen->h - 16, str, false);
    }
    if(menu->next)
    {
        snprintf(str, sizeof(str), "%s >", menu->next->name ? menu->next->name : "");
        draw_drawtext(304 - draw_gettextwidth(str) + nudge, drawscreen->h - 16, str, false);
    }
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
        skully = menu->els[i].y - skullpic->h / 2 + skullpic->yoffs;
        skullx = menu_getleftmost(menu) - 12 - skullpic->w + skullpic->xoffs;
        draw_scaledpic(skullframes[skullframe]->cache, NULL, colormap->maps[0], skullx << FIXEDSHIFT, skully << FIXEDSHIFT);
    }

    menu_drawpages(menu, time);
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
    menu_t *page;

    if(!menu)
        return;

    if(menu->bindel)
    {
        if(input_lastbutton == SDL_SCANCODE_BACKSPACE)
            input_rebind(SDL_SCANCODE_UNKNOWN, menu->bindel->bind.cmd);
        else if(input_lastbutton != SDL_SCANCODE_UNKNOWN && input_lastbutton != SDL_SCANCODE_ESCAPE)
            input_rebind(input_lastbutton, menu->bindel->bind.cmd);

        if(input_lastbutton != SDL_SCANCODE_UNKNOWN)
        {
            snd_playsoundlocal(sfx_pistol);
            menu->bindel = NULL;
        }
        input_consume();
        return;
    }

    if(input_typechar == TYPECHAR_ESC && !menu->lockescape)
    {
        input_consume();
        menu->bindel = NULL;
        curmenu = menu->parent;
        if(!curmenu)
            snd_playsoundlocal(sfx_swtchx);
        else
            snd_playsoundlocal(sfx_swtchn);
        return;
    }

    if(menu->selection < 0
    || (menu->els[menu->selection].type != MENUEL_SLIDER
    && menu->els[menu->selection].type != MENUEL_TEXTBOX))
    {
        page = NULL;
        if(input_typechar == TYPECHAR_LEFT)
            page = menu->prev;
        else if(input_typechar == TYPECHAR_RIGHT)
            page = menu->next;

        if(page)
        {
            curmenu = page;
            snd_playsoundlocal(sfx_pstop);
            input_consume();
            return;
        }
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

    if(menu->selection >= 0
    && (input_typechar == ' ' || input_typechar == '\n')
    && menu->els[menu->selection].type == MENUEL_BIND)
    {
        menu->bindel = &menu->els[menu->selection];
        snd_playsoundlocal(sfx_pstop);
    }

    if(menu->selection >= 0 && menu->els[menu->selection].type == MENUEL_TEXTBOX)
        textinput_input(&menu->els[menu->selection].textbox);
    if(menu->selection >= 0 && menu->els[menu->selection].type == MENUEL_SLIDER)
        menu_sliderinput(&menu->els[menu->selection]);

    input_consume();
}