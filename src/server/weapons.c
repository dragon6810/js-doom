#include "weapon.h"

#include <assert.h>
#include <string.h>

#include "client.h"
#include "level.h"
#include "lineatk.h"
#include "move.h"
#include "net.h"
#include "player.h"
#include "rand.h"
#include "snd.h"

void A_Light0(void)
{

}

void A_Light1(void)
{

}

void A_Light2(void)
{

}

void A_Punch(void)
{
    int i;

    int edict;
    float slope;
    angle_t angle;
    netbuf_t buf;
    int dmg;

    if(!curwpnplayer || !curwpnplayer->mobj)
        return;

    dmg = 2 * (prand() % 10 + 1);
    if(curwpnplayer->info.berserktime >= 0)
        dmg *= 10;

    edict = (int)(curwpnplayer->mobj - mobjs);
    level_setmobjstate(curwpnplayer->mobj, S_PLAY_ATK2);

    angle = curwpnplayer->mobj->info.angle;
    slope = lineatk_findslope(curwpnplayer->mobj, angle, 64);
    lineatk(dmg, curwpnplayer->mobj, angle, 64, slope);

    if(lineatkobj)
    {
        for(i=0; i<MAX_CLIENT; i++)
            if(clients[i].state != CLSTATE_DC && &clients[i].player == curwpnplayer)
                break;
        if(i >= MAX_CLIENT)
            return;
        angle = ANGATAN2(lineatkobj->info.y - curwpnplayer->mobj->info.y, lineatkobj->info.x - curwpnplayer->mobj->info.x);
        curwpnplayer->mobj->info.angle = angle;
        netbuf_init(&buf);
        netbuf_writeu8(&buf, SVC_SETANGLE);
        netbuf_writeu32(&buf, angle);
        netchan_queue(&clients[i].chan, &buf);
        netbuf_free(&buf);

        snd_queueedict(sfx_punch, lineatkobj - mobjs);
    }
}

void A_Saw(void)
{
    int i;

    int edict;
    float slope;
    angle_t angle;
    netbuf_t buf;

    if(!curwpnplayer || !curwpnplayer->mobj)
        return;

    edict = (int)(curwpnplayer->mobj - mobjs);
    level_setmobjstate(curwpnplayer->mobj, S_PLAY_ATK2);

    angle = curwpnplayer->mobj->info.angle;
    angle += ((prand() - prand()) << 18);
    slope = lineatk_findslope(curwpnplayer->mobj, angle, 65);
    lineatk(2 * (prand() % 10 + 1), curwpnplayer->mobj, angle, 65, slope);

    if(lineatkobj)
    {
        angle = ANGATAN2(lineatkobj->info.y - curwpnplayer->mobj->info.y, lineatkobj->info.x - curwpnplayer->mobj->info.x);
        if(angle - curwpnplayer->mobj->info.angle > ANG180)
        {
            if(angle - curwpnplayer->mobj->info.angle < -ANG90 / 20)
                angle = angle + ANG90 / 21;
            else
                angle = curwpnplayer->mobj->info.angle - ANG90 / 20;
        }
        else
        {
            if(angle - curwpnplayer->mobj->info.angle > ANG90 / 20)
                angle = angle - ANG90 / 21;
            else
                angle = curwpnplayer->mobj->info.angle + ANG90 / 20;
        }
        for(i=0; i<MAX_CLIENT; i++)
            if(clients[i].state != CLSTATE_DC && &clients[i].player == curwpnplayer)
                break;
        if(i >= MAX_CLIENT)
            return;
        curwpnplayer->mobj->info.angle = angle;
        netbuf_init(&buf);
        netbuf_writeu8(&buf, SVC_SETANGLE);
        netbuf_writeu32(&buf, angle);
        netchan_queue(&clients[i].chan, &buf);
        netbuf_free(&buf);

        snd_queueedict(sfx_sawhit, curwpnplayer->mobj - mobjs);

        level_mobjheights(curwpnplayer->mobj);
        if(curwpnplayer->mobj->info.z <= mobjfloorheight)
        {
            curwpnplayer->mobj->info.xvel += ANGCOS(angle) * 3.125 * 35.0;
            curwpnplayer->mobj->info.yvel += ANGSIN(angle) * 3.125 * 35.0;
        }
    }
    else
    {
        snd_queueedict(sfx_sawful, curwpnplayer->mobj - mobjs);
    }
}

void A_FirePistol()
{
    int edict;
    float slope;
    angle_t angle;

    if(!curwpnplayer || !curwpnplayer->mobj)
        return;

    edict = (int)(curwpnplayer->mobj - mobjs);
    snd_queueedict(sfx_pistol, edict);
    level_setmobjstate(curwpnplayer->mobj, S_PLAY_ATK2);

    angle = curwpnplayer->mobj->info.angle;
    slope = lineatk_bulletslope(curwpnplayer->mobj);
    if(refiring)
        angle += ((prand() - prand()) << 18);
    lineatk(5 * (prand() % 3 + 1), curwpnplayer->mobj, angle, 2048, slope);

    curwpnplayer->info.ammo[wpndefs[WEAPON_PIST].ammo]--;
}

void A_FireShotgun()
{
    int i;
    float slope;

    int edict;

    if(!curwpnplayer || !curwpnplayer->mobj)
        return;

    edict = (int)(curwpnplayer->mobj - mobjs);
    snd_queueedict(sfx_shotgn, edict);
    level_setmobjstate(curwpnplayer->mobj, S_PLAY_ATK2);

    slope = lineatk_bulletslope(curwpnplayer->mobj);
    for(i=0; i<7; i++)
        lineatk(5 * (prand() % 3 + 1), curwpnplayer->mobj, curwpnplayer->mobj->info.angle + ((prand() - prand()) << 18), 2048, slope);

    curwpnplayer->info.ammo[wpndefs[WEAPON_SHOT].ammo]--;
}

void A_FireCGun()
{
    int edict;
    float slope;
    angle_t angle;

    if(!curwpnplayer || !curwpnplayer->mobj)
        return;

    edict = (int)(curwpnplayer->mobj - mobjs);
    snd_queueedict(sfx_pistol, edict);
    level_setmobjstate(curwpnplayer->mobj, S_PLAY_ATK2);

    angle = curwpnplayer->mobj->info.angle;
    slope = lineatk_bulletslope(curwpnplayer->mobj);
    if(refiring)
        angle += ((prand() - prand()) << 18);
    lineatk(5 * (prand() % 3 + 1), curwpnplayer->mobj, angle, 2048, slope);

    curwpnplayer->info.ammo[wpndefs[WEAPON_CHAIN].ammo]--;
}

static void spawnrocket(mobjtype_t type, angle_t angle, float slope)
{
    int edict;
    object_t *mobj;
    float tryx, tryy;

    edict = level_findnewedict();
    assert(edict >= 0);
    mobj = &mobjs[edict];

    memset(mobj, 0, sizeof(object_t));
    mobj->info.exists = true;
    mobj->info.type = type;
    mobj->info.x = curwpnplayer->mobj->info.x;
    mobj->info.y = curwpnplayer->mobj->info.y;
    mobj->info.z = curwpnplayer->mobj->info.z + 32;
    mobj->info.angle = angle;
    mobj->info.attacker = curwpnplayer->mobj - mobjs;
    mobj->info.health = mobjinfo[type].spawnhealth;
    mobj->info.flags = mobjinfo[type].flags;
    mobj->info.height = mobjinfo[type].height;

    mobj->info.state = mobjinfo[type].spawnstate;
    if(mobjinfo[type].seesound)
        snd_queueedict(mobjinfo[type].seesound, edict);

    mobj->info.xvel = ANGCOS(angle) * mobjinfo[type].speed * 35.0;
    mobj->info.yvel = ANGSIN(angle) * mobjinfo[type].speed * 35.0;
    mobj->info.zvel = slope * mobjinfo[type].speed * 35.0;

    mobj->info.attacker = curwpnplayer->mobj - mobjs;
    
    level_placemobj(mobj);
    level_addmobjthinker(mobj);

    tryx = mobj->info.x + mobj->info.xvel / 35.0 / 2;
    tryy = mobj->info.y + mobj->info.yvel / 35.0 / 2;
    if(move_validpos(mobj, tryx, tryy))
    {
        level_unplacemobj(mobj);
        mobj->info.x = tryx;
        mobj->info.y = tryy;
        level_placemobj(mobj);
    }
    else
    {
        mobj->info.xvel = mobj->info.yvel = mobj->info.zvel = 0;
        mobj->info.flags &= ~MF_MISSILE;
        level_setmobjstate(mobj, mobjinfo[mobj->info.type].deathstate);
        if(mobjinfo[mobj->info.type].deathsound)
            snd_queueedict(mobjinfo[mobj->info.type].deathsound, mobj - mobjs);
    }
}

void A_FireMissile()
{
    int edict;
    float slope;
    angle_t angle;

    if(!curwpnplayer || !curwpnplayer->mobj)
        return;
    
    level_setmobjstate(curwpnplayer->mobj, S_PLAY_ATK2);

    angle = curwpnplayer->mobj->info.angle;
    slope = lineatk_findslope(curwpnplayer->mobj, angle, 1024);
    if(!lineatkobj)
    {
        angle += 1 << 26;
        slope = lineatk_findslope(curwpnplayer->mobj, angle, 1024);
    }
    if(!lineatkobj)
    {
        angle -= 2 << 26;
        slope = lineatk_findslope(curwpnplayer->mobj, angle, 1024);
    }
    if(!lineatkobj)
    {
        angle = curwpnplayer->mobj->info.angle;
        slope = 0;
    }
    
    spawnrocket(MT_ROCKET, angle, slope);

    curwpnplayer->info.ammo[wpndefs[WEAPON_ROCKET].ammo]--;
}

void A_FirePlasma()
{
    int edict;
    float slope;
    angle_t angle;

    if(!curwpnplayer || !curwpnplayer->mobj)
        return;
    
    level_setmobjstate(curwpnplayer->mobj, S_PLAY_ATK2);

    angle = curwpnplayer->mobj->info.angle;
    slope = lineatk_findslope(curwpnplayer->mobj, angle, 1024);
    if(!lineatkobj)
    {
        angle += 1 << 26;
        slope = lineatk_findslope(curwpnplayer->mobj, angle, 1024);
    }
    if(!lineatkobj)
    {
        angle -= 2 << 26;
        slope = lineatk_findslope(curwpnplayer->mobj, angle, 1024);
    }
    if(!lineatkobj)
    {
        angle = curwpnplayer->mobj->info.angle;
        slope = 0;
    }

    spawnrocket(MT_PLASMA, angle, slope);

    curwpnplayer->info.ammo[wpndefs[WEAPON_PLASMA].ammo]--;
}

void A_BFGsound()
{
    snd_queueedict(sfx_bfg, curwpnplayer->mobj - mobjs);
}

void A_GunFlash()
{
    
}

void A_FireBFG()
{
    float slope;
    angle_t angle;

    if(!curwpnplayer || !curwpnplayer->mobj)
        return;
    
    level_setmobjstate(curwpnplayer->mobj, S_PLAY_ATK2);

    angle = curwpnplayer->mobj->info.angle;
    slope = lineatk_findslope(curwpnplayer->mobj, angle, 1024);
    if(!lineatkobj)
    {
        angle += 1 << 26;
        slope = lineatk_findslope(curwpnplayer->mobj, angle, 1024);
    }
    if(!lineatkobj)
    {
        angle -= 2 << 26;
        slope = lineatk_findslope(curwpnplayer->mobj, angle, 1024);
    }
    if(!lineatkobj)
    {
        angle = curwpnplayer->mobj->info.angle;
        slope = 0;
    }

    spawnrocket(MT_BFG, angle, slope);

    curwpnplayer->info.ammo[wpndefs[WEAPON_BFG].ammo] -= 40;
}

static void bfgtracer(object_t* shooter, angle_t angle)
{
    int i;

    float slope;
    int dmg;
    int edict;
    object_t *fog;

    slope = lineatk_findslope(shooter, angle, 1024);
    if(!lineatkobj)
        return;
    for(i=dmg=0; i<15; i++)
        dmg += (prand() & 7) + 1;
    isbfg = true;
    lineatk(dmg, shooter, angle, 1024, slope);
    isbfg = false;
    if(!lineatkobj)
        return;

    edict = level_findnewedict();
    if(edict < 0)
        return;
    fog = &mobjs[edict];

    memset(fog, 0, sizeof(object_t));
    fog->info.exists = true;
    fog->info.type = MT_EXTRABFG;
    fog->info.x = lineatkobj->info.x;
    fog->info.y = lineatkobj->info.y;
    fog->info.z = lineatkobj->info.z + lineatkobj->info.height / 4;
    fog->info.attacker = -1;
    fog->info.health = mobjinfo[MT_EXTRABFG].spawnhealth;
    fog->info.flags = mobjinfo[MT_EXTRABFG].flags;
    fog->info.height = mobjinfo[MT_EXTRABFG].height;
    fog->info.state = mobjinfo[MT_EXTRABFG].spawnstate;
    fog->info.xvel = 0;
    fog->info.yvel = 0;
    fog->info.zvel = 0;

    level_placemobj(fog);
    level_addmobjthinker(fog);
}

void A_BFGSpray()
{
    int i;
    
    object_t *shooter;
    angle_t angle;

    if(!curmobj)
        return;
    if(curmobj->info.attacker < 0)
        return;
    
    shooter = &mobjs[curmobj->info.attacker];

    for(i=0; i<40; i++)
    {
        angle = curmobj->info.angle - ANG45 + ANG90 / 40 * i;
        bfgtracer(shooter, angle);
    }
}