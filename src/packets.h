#ifndef _PACKETS_H
#define _PACKETS_H

#include "level.h"
#include "player.h"

#define MAX_CLIENT 11

// how many commands each input packet carries (the newest plus older ones)
#define CMD_BACKUP 4

#define FIELD_EXISTS 0x0001 // uint8_t
#define FIELD_X 0x0002 // float
#define FIELD_Y 0x0004 // float
#define FIELD_Z 0x0008 // float
#define FIELD_ANGLE 0x0010 // uint32_t (angle_t)
#define FIELD_STATE 0x0020 // int16_t
#define FIELD_TYPE 0x0040 // int16_t
#define FIELD_XVEL 0x0080 // float
#define FIELD_YVEL 0x0100 // float
#define FIELD_ZVEL 0x0200 // float
#define FIELD_COLOR 0x0400 // uint8_t
#define FIELD_HEALTH 0x0800 // int16_t
#define FIELD_FLAGS 0x1000 // int32_t
#define FIELD_HEIGHT 0x2000 // int16_t

#define SFIELD_FLOOR 0x01 // float
#define SFIELD_CEIL  0x02 // float
#define SFIELD_FLOORTEX 0x04 // int16_t
#define SFIELD_SPECIAL 0x08 // uint8_t
#define SFIELD_LIGHT 0x10 // uint8_t

#define LFIELD_UPPER 0x01 // int16_t
#define LFIELD_MID   0x02 // int16_t
#define LFIELD_LOWER 0x04 // int16_t

#define PFIELD_FLAGS 0x0001 // uint8_t
#define PFIELD_ARMOR 0x0002 // uint16_t
#define PFIELD_WEAPONS 0x0004 // uint16_t
#define PFIELD_BULLETS 0x0008 // uint16_t
#define PFIELD_SHELLS 0x0010 // uint16_t
#define PFIELD_ROCKETS 0x0020 // uint16_t
#define PFIELD_CELLS 0x0040 // uint16_t
#define PFIELD_FRAGS 0x0080 // uint16_t
#define PFIELD_WPNST 0x0100 // int16_t
#define PFIELD_CURWPN 0x0200 // uint8_t (weapon_e)
#define PFIELD_PENDWPN 0x0400 // uint8_t (weapon_e)
#define PFIELD_WPNTIME 0x0800 // float
#define PFIELD_SHADOWTIME 0x1000 // float
#define PFIELD_BERSERKTIME 0x2000 // float
#define PFIELD_RADSUITTIME 0x4000 // float
#define PFIELD_INVULNTIME 0x8000 // float

#define BFIELD_EDICT 0x01 // int16_t
#define BFIELD_FRAGS 0x02 // uint16_t
#define BFIELD_NAME  0x04 // char[PLAYER_MAXNAME+1]

#define SND_HASEDICT 0x01 // uint16_t edict
#define SND_HASPOS   0x02 // float x, float y

#define MAX_CLMSG 256

typedef enum
{
    CHANNEL_STD=0,
    CHANNEL_CHAT
} channel_e;

typedef struct
{
    float floorheight;
    float ceilheight;
    int16_t floortex; // flat index from F_START, 0 for none
    uint8_t special;
    uint8_t light;
} sectorinfo_t;

typedef struct
{
    int16_t edict; // -1 for none
    uint16_t frags;
    char name[PLAYER_MAXNAME+1];
} boardinfo_t;

typedef struct
{
    int16_t upper, mid, lower; // textures, -1 for none
} sideinfo_t;

typedef enum
{
    CVS_HANDSHAKE=0, // char username[PLAYER_MAXNAME+1]
    SVC_SERVERFULL, //
    SVC_NAMETAKEN, //
    SVC_HANDSHAKE, // int32_t clientid, uint8_t phase, int16_t nwads, char[13][nwads] wadnames (in order)
    SVC_CHANGELEVEL, // int8_t episode, int8_t map
    SVC_ENTDELTAS, // n times (uint16_t edict, uint16_t fields, <fields>) 0xFFFF, n times (uint16_t sector, uint8_t fields, <fields>) 0xFFFF
    CSV_INPUT, // uint8_t n, n times (uint8_t flags, uint32_t (angle_t) angle, uint8_t switchwpn, float frametime), oldest first, last is this packet's seq
    CSV_USE, //
    SVC_PLAYERDELTAS, // uint32_t fields, <fields>
    SVC_SOUND, // uint8_t sfxid, uint8_t flags, [uint16_t edict] OR [float x, float y]
    SVC_SETPLAYEDICT, // int32_t newedict
    CSV_RESPAWN, // 
    SVC_PICKUP, // (use purely for sound and fade, doesn't say what you got)
    SVC_FINISHROUND, // switch to intermission screen until CHANGELEVEL packet
    SVC_PHASETICS, // int32_t phasetics
    SVC_SETANGLE, // uint32_t (angle_t) angle
    SVC_DAMAGEDIR, // int8_5 dir (-1 = left, 0 = forward, 1 = right)
    CSV_COMMAND, // char command[] (max COMMAND_MAXCOMMAND+1)
    SVC_MESSAGE, // uint8_t channel, char message[] (max MAX_CLMSG+1)
    SVC_CVAR, // int16_t cvar, float value
} packet_e;

typedef struct
{
    int maxmobj;
    objinfo_t mobjs[MAX_MOBJ];
    sectorinfo_t *sectorinfos;
    sideinfo_t *sideinfos;
    boardinfo_t leaderboard[MAX_CLIENT];
} gamestate_t;

#endif