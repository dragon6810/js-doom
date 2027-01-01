#include "controls.h"

#include "menu.h"

static menuel_t controls_moveels[] =
{
    { .x = 160, .y = 12, .xalign = ALIGN_CENTER, .type = MENUEL_TEXT, .text.text = "movement", .text.width = 0, },
    { .x = 160, .y = 28, .xalign = ALIGN_CENTER, .type = MENUEL_BIND, .bind.name = "forward", .bind.cmd = "+cl_forward", },
    { .x = 160, .y = 46, .xalign = ALIGN_CENTER, .type = MENUEL_BIND, .bind.name = "left", .bind.cmd = "+cl_left", },
    { .x = 160, .y = 64, .xalign = ALIGN_CENTER, .type = MENUEL_BIND, .bind.name = "back", .bind.cmd = "+cl_back", },
    { .x = 160, .y = 82, .xalign = ALIGN_CENTER, .type = MENUEL_BIND, .bind.name = "right", .bind.cmd = "+cl_right", },
    { .x = 160, .y = 100, .xalign = ALIGN_CENTER, .type = MENUEL_BIND, .bind.name = "walk", .bind.cmd = "-cl_sprint", },
    { .x = 160, .y = 118, .xalign = ALIGN_CENTER, .type = MENUEL_BIND, .bind.name = "turn left", .bind.cmd = "+cl_turnleft", },
    { .x = 160, .y = 136, .xalign = ALIGN_CENTER, .type = MENUEL_BIND, .bind.name = "turn right", .bind.cmd = "+cl_turnright", },
};

static menuel_t controls_actionels[] =
{
    { .x = 160, .y = 12, .xalign = ALIGN_CENTER, .type = MENUEL_TEXT, .text.text = "actions", .text.width = 0, },
    { .x = 160, .y = 28, .xalign = ALIGN_CENTER, .type = MENUEL_BIND, .bind.name = "fire", .bind.cmd = "+cl_fire", },
    { .x = 160, .y = 46, .xalign = ALIGN_CENTER, .type = MENUEL_BIND, .bind.name = "use/respawn", .bind.cmd = "use", },
    { .x = 160, .y = 64, .xalign = ALIGN_CENTER, .type = MENUEL_BIND, .bind.name = "leaderboard", .bind.cmd = "+cl_leaderboard", },
};

static menuel_t controls_weaponels[] =
{
    { .x = 160, .y = 12, .xalign = ALIGN_CENTER, .type = MENUEL_TEXT, .text.text = "weapons", .text.width = 0, },
    { .x = 160, .y = 28, .xalign = ALIGN_CENTER, .type = MENUEL_BIND, .bind.name = "fist/chainsaw", .bind.cmd = "switchwpn 1", },
    { .x = 160, .y = 46, .xalign = ALIGN_CENTER, .type = MENUEL_BIND, .bind.name = "pistol", .bind.cmd = "switchwpn 2", },
    { .x = 160, .y = 64, .xalign = ALIGN_CENTER, .type = MENUEL_BIND, .bind.name = "shotgun", .bind.cmd = "switchwpn 3", },
    { .x = 160, .y = 82, .xalign = ALIGN_CENTER, .type = MENUEL_BIND, .bind.name = "chaingun", .bind.cmd = "switchwpn 4", },
    { .x = 160, .y = 100, .xalign = ALIGN_CENTER, .type = MENUEL_BIND, .bind.name = "rocket launcher", .bind.cmd = "switchwpn 5", },
    { .x = 160, .y = 118, .xalign = ALIGN_CENTER, .type = MENUEL_BIND, .bind.name = "plasma rifle", .bind.cmd = "switchwpn 6", },
    { .x = 160, .y = 136, .xalign = ALIGN_CENTER, .type = MENUEL_BIND, .bind.name = "BFG 9000", .bind.cmd = "switchwpn 7", },
};

static menu_t controls_pages[] =
{
    { sizeof(controls_moveels) / sizeof(menuel_t), controls_moveels, NULL, false, false, 1, 0, NULL, NULL, "movement", NULL, },
    { sizeof(controls_actionels) / sizeof(menuel_t), controls_actionels, NULL, false, false, 1, 0, NULL, NULL, "actions", NULL, },
    { sizeof(controls_weaponels) / sizeof(menuel_t), controls_weaponels, NULL, false, false, 1, 0, NULL, NULL, "weapons", NULL, },
};

void controls_open(void)
{
    int i;

    for(i=0; i<sizeof(controls_pages)/sizeof(menu_t); i++)
    {
        if(i)
            controls_pages[i].prev = &controls_pages[i - 1];
        if(i < sizeof(controls_pages) / sizeof(menu_t) - 1)
            controls_pages[i].next = &controls_pages[i + 1];
        controls_pages[i].parent = curmenu;
        controls_pages[i].darken = curmenu->darken;
    }
    curmenu = controls_pages;
}