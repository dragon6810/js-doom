#include "visweapon.h"

#include <assert.h>

#include "connection.h"
#include "clsnd.h"
#include "draw.h"
#include "lineatk.h"
#include "player.h"
#include "rand.h"
#include "render.h"
#include "snd.h"
#include "wad.h"

statenum_t flashstate = S_NULL;
float flashtime = 0;

bool weaponprediction = false;

static statenum_t lastfiredstate = S_NULL;
static statenum_t readyanim = S_NULL;
static float readytime = 0;

bool isrampage = false;

void A_Light0(void)
{
    muzzlelight = 0;
}

void A_Light1(void)
{
    muzzlelight = 1;
}

void A_Light2(void)
{
    muzzlelight = 2;
}

static void setflash(statenum_t state)
{
    flashstate = state;
    flashtime = 0;
    if(flashstate != S_NULL && states[flashstate].action)
        states[flashstate].action();
}

void visweapon_draw(float progtime)
{
    int sectorlight, level;
    statenum_t drawstate;
    uint8_t *map;
    lumpinfo_t *lump;
    float bob, xoffs, yoffs;
    angle_t angle;

    bob = player_calcbobamp(player.mobj);

    angle = (angle_t)(128.0 * progtime * 35.0) << (32 - 13);

    sectorlight = 15;
    if(player.mobj->ssector)
    {
        sectorlight = (player.mobj->ssector->sector->light >> LIGHTSHIFT) + muzzlelight;
        sectorlight = CLAMP(sectorlight, 0, LIGHTLEVELS - 1);
    }

    if(forcecolormap >= 0)
        map = &colormap->maps[forcecolormap];
    else
        map = scalemap[sectorlight][SCALEBANDS-1];

    xoffs = bob * ANGCOS(angle);
    yoffs = 16 + bob * ANGSIN(angle & (ANG180 - 1));
    if(player.info.weapon.state == wpndefs[player.info.weapon.cur].upst)
        yoffs += player.info.weapon.time * (6.0*35.0);
    else if(player.info.weapon.state == wpndefs[player.info.weapon.cur].downst)
        yoffs += 128 - player.info.weapon.time * (6.0*35.0);

    if(player.mobj->info.flags & MF_SHADOW)
        dofuzz = player.info.shadowtime * 35.0 > 128 || (int) (player.info.shadowtime * 35.0) & 8;

    drawstate = readyanim != S_NULL ? readyanim : player.info.weapon.state;
    lump = &lumps[sprites[states[drawstate].sprite].frames[states[drawstate].frame&0x7FFF].rotlumps[0]];
    wad_cache(lump);
    draw_scaledpic(lump->cache, NULL, map, FLOATTOFIXED(xoffs), FLOATTOFIXED(yoffs));

    if(flashstate != S_NULL)
    {
        if(forcecolormap >= 0)
            map = &colormap->maps[forcecolormap];
        else
            map = colormap->maps[0];
        lump = &lumps[sprites[states[flashstate].sprite].frames[states[flashstate].frame&0x7FFF].rotlumps[0]];
        wad_cache(lump);
        draw_scaledpic(lump->cache, NULL, map, FLOATTOFIXED(xoffs), FLOATTOFIXED(yoffs));
    }

    dofuzz = false;
}

void visweapon_tick(float ft)
{
    wpndef_t *def = &wpndefs[player.info.weapon.cur];
    if(player.info.weapon.state == def->readyst)
        lastfiredstate = S_NULL;
    else if(refiring && player.info.weapon.state == def->firest && !states[def->firest].action)
        lastfiredstate = S_NULL;

    if(player.info.weapon.state == def->readyst)
    {
        if(readyanim == S_NULL || states[readyanim].sprite != states[def->readyst].sprite)
        {
            readyanim = def->readyst;
            readytime = 0;
        }
        readytime += ft;
        while(states[readyanim].tics > 0 && readytime >= states[readyanim].tics / 35.0)
        {
            readytime -= states[readyanim].tics / 35.0;
            readyanim = states[readyanim].nextstate;
        }
    }
    else
        readyanim = S_NULL;

    if(flashstate != S_NULL && !weaponprediction)
    {
        flashtime += ft;
        while(flashstate != S_NULL && flashtime >= states[flashstate].tics / 35.0)
        {
            flashtime -= states[flashstate].tics / 35.0;
            flashstate = states[flashstate].nextstate;
            if(flashstate != S_NULL && states[flashstate].action)
                states[flashstate].action();
        }
    }
}

void A_Punch()
{
    angle_t angle;

    angle = player.mobj->info.angle;
    lineatk_findslope(player.mobj, player.mobj->info.angle, 64);

    if(lineatkobj)
    {
        angle = ANGATAN2(lineatkobj->info.y - player.mobj->info.y, lineatkobj->info.x - player.mobj->info.x);
        player.mobj->info.angle = angle;
    }

    if(weaponprediction)
        return;
    if(lastfiredstate == player.info.weapon.state && !justrefired)
        return;
    lastfiredstate = player.info.weapon.state;
}

void A_Saw()
{
    angle_t angle;

    angle = player.mobj->info.angle;
    lineatk_findslope(player.mobj, player.mobj->info.angle, 65);

    if(lineatkobj)
    {
        angle = ANGATAN2(lineatkobj->info.y - player.mobj->info.y, lineatkobj->info.x - player.mobj->info.x);
        if(angle - player.mobj->info.angle > ANG180)
        {
            if(angle - player.mobj->info.angle < -ANG90 / 20)
                angle = angle + ANG90 / 21;
            else
                angle = player.mobj->info.angle - ANG90 / 20;
        }
        else
        {
            if(angle - player.mobj->info.angle > ANG90 / 20)
                angle = angle - ANG90 / 21;
            else
                angle = player.mobj->info.angle + ANG90 / 20;
        }

        player.mobj->info.angle = angle;

        level_mobjheights(player.mobj);
        if(player.mobj->info.z <= mobjfloorheight)
        {
            player.mobj->info.xvel += ANGCOS(angle) * 3.125 * 35.0;
            player.mobj->info.yvel += ANGSIN(angle) * 3.125 * 35.0;
        }
    }

    if(weaponprediction)
        return;
    if(lastfiredstate == player.info.weapon.state && !justrefired)
        return;
    lastfiredstate = player.info.weapon.state;

    if(lineatkobj)
        snd_playsoundedict(sfx_sawhit, serverconn.edict);
    else
        snd_playsoundedict(sfx_sawful, serverconn.edict);
}

void A_FirePistol()
{
    if(weaponprediction)
        return;
    if(lastfiredstate == player.info.weapon.state && !justrefired)
        return;
    lastfiredstate = player.info.weapon.state;

    setflash(S_PISTOLFLASH);
    snd_playsoundedict(sfx_pistol, serverconn.edict);

    curwpnplayer->info.ammo[wpndefs[WEAPON_PIST].ammo]--;
}

void A_FireShotgun()
{
    if(weaponprediction)
        return;
    if(lastfiredstate == player.info.weapon.state && !justrefired)
        return;
    lastfiredstate = player.info.weapon.state;

    setflash(S_SGUNFLASH1);
    snd_playsoundedict(sfx_shotgn, serverconn.edict);

    curwpnplayer->info.ammo[wpndefs[WEAPON_SHOT].ammo]--;
}

void A_FireCGun()
{
    if(weaponprediction)
        return;
    if(lastfiredstate == player.info.weapon.state && !justrefired)
        return;
    lastfiredstate = player.info.weapon.state;

    setflash(S_CHAINFLASH1 + player.info.weapon.state - S_CHAIN1);
    snd_playsoundedict(sfx_pistol, serverconn.edict);

    curwpnplayer->info.ammo[wpndefs[WEAPON_CHAIN].ammo]--;
}

void A_FireMissile()
{
    if(weaponprediction)
        return;
    if(lastfiredstate == player.info.weapon.state && !justrefired)
        return;
    lastfiredstate = player.info.weapon.state;

    snd_playsoundedict(sfx_rlaunc, serverconn.edict);

    curwpnplayer->info.ammo[wpndefs[WEAPON_ROCKET].ammo]--;
}

void A_FirePlasma()
{
    if(weaponprediction)
        return;
    if(lastfiredstate == player.info.weapon.state && !justrefired)
        return;
    lastfiredstate = player.info.weapon.state;

    setflash(S_PLASMAFLASH1 + (mrand() & 1));
    snd_playsoundedict(sfx_plasma, serverconn.edict);

    curwpnplayer->info.ammo[wpndefs[WEAPON_PLASMA].ammo]--;
}

void A_BFGsound()
{
    if(weaponprediction)
        return;
    if(lastfiredstate == player.info.weapon.state && !justrefired)
        return;
    lastfiredstate = player.info.weapon.state;

    snd_playsoundedict(sfx_bfg, serverconn.edict);
}

void A_GunFlash()
{
    if(weaponprediction)
        return;
    if(lastfiredstate == player.info.weapon.state && !justrefired)
        return;
    lastfiredstate = player.info.weapon.state;

    setflash(player.info.weapon.cur == WEAPON_BFG ? S_BFGFLASH1 : S_MISSILEFLASH1);
}

void A_FireBFG()
{
    if(weaponprediction)
        return;
    if(lastfiredstate == player.info.weapon.state && !justrefired)
        return;
    lastfiredstate = player.info.weapon.state;

    curwpnplayer->info.ammo[wpndefs[WEAPON_BFG].ammo] -= 40;
}

void A_BFGSpray()
{

}