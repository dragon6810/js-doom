#ifndef _PLAYER_H
#define _PLAYER_H

#include "doommath.h"
#include "level.h"
#include "think.h"
#include "weapon.h"

#define CMD_FORWARD 0x01
#define CMD_BACK 0x02
#define CMD_LEFT 0x04
#define CMD_RIGHT 0x08
#define CMD_FIRE 0x10
#define CMD_SPRINT 0x20

#define PFLAG_BLUARMOR 0x01
#define PFLAG_BACKPACK 0x02
#define PFLAG_BLUCARD 0x04
#define PFLAG_YELCARD 0x08
#define PFLAG_REDCARD 0x10
#define PFLAG_BLUSKUL 0x20
#define PFLAG_YELSKUL 0x40
#define PFLAG_REDSKUL 0x80

#define PLAYER_MAXNAME 16

#define VIEWHEIGHT 41

typedef struct
{
    int flags;
    int armor;
    int weapons; // each bit is a flag (bit is 1 << (weapon))
    int ammo[NUM_AMMO];
    int frags;
    wpnst_t weapon;
    float shadowtime; // 0 if shadow is off, otherwise countdown in seconds
    float berserktime; // <0 = no berserk, zero and up is # of seconds with berserk
    float radsuittime; // 0 if radsuit is off, otherwise countdown in seconds
    float invulntime; // same as above
} playerinfo_t;

typedef struct
{
    uint8_t flags; // CMD_XX
    angle_t angle;
    uint8_t switchwpn; // WEAPON_NONE if no switch
    float frametime;
} playercmd_t;

typedef struct player_s
{
    object_t *mobj;
    playerinfo_t info;
    thinker_t *thinker;
    playercmd_t lastcmd;
    float pickupcnt;
    char name[PLAYER_MAXNAME + 1];

    bool dumb; // 'dumb' player, true for client, false for server
} player_t;

extern player_t player;

extern float pviewheight, deltaviewheight;
extern playerinfo_t defaultplayerinfo;

void player_init(void);
void player_addthinker(player_t* player);
void player_free(player_t* player);
// default spawn values
void player_initinfo(playerinfo_t* info);
void player_docmd(player_t* play, const playercmd_t* cmd);
float player_calcbobamp(object_t* playobj);
float player_calcheadbob(object_t* playobj, float time);
void player_tickviewheight(object_t* playobj, float frametime);
float player_getviewheight(object_t* playobj, float time);
int player_maxammo(player_t* player, ammo_e ammo);
void player_use(player_t* player);
// tells the player's client to face angle (server only, the client's version does nothing)
void player_queuesetangle(player_t* player, angle_t angle);
void player_damagedir(player_t* player, angle_t relative);

#endif