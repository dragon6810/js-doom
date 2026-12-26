#include "mus.h"

#include <SDL.h>
#include <math.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

#include "../../Nuked-OPL3/opl3.h"

#include "clsnd.h"
#include "options.h"
#include "wad.h"

#define OPL_VOICES   18
#define MUS_NCHANS   16
#define MUS_SRATE    44100
#define MUS_TICRATE  140
#define SPT          (MUS_SRATE / MUS_TICRATE)

#define MUS_PERCCHAN 15
#define MUS_PERCMIN  35
#define MUS_PERCMAX  81

#define GM_FIXED     0x0001
#define GM_2VOICE    0x0004

/* operator slot offsets for channels 0-8, channels 9-17 are the same in the second register bank */
static const int modoff[9] = {  0,  1,  2,  8,  9, 10, 16, 17, 18 };
static const int caroff[9] = {  3,  4,  5, 11, 12, 13, 19, 20, 21 };

/* same as doom's */
static const uint8_t volcurve[128] =
{
      0,   1,   3,   5,   6,   8,  10,  11,  13,  14,  16,  17,  19,  20,  22,  23,
     25,  26,  27,  29,  30,  32,  33,  34,  36,  37,  39,  41,  43,  45,  47,  49,
     50,  52,  54,  55,  57,  59,  60,  61,  63,  64,  66,  67,  68,  69,  71,  72,
     73,  74,  75,  76,  77,  79,  80,  81,  82,  83,  84,  84,  85,  86,  87,  88,
     89,  90,  91,  92,  92,  93,  94,  95,  96,  96,  97,  98,  99,  99, 100, 101,
    101, 102, 103, 103, 104, 105, 105, 106, 107, 107, 108, 109, 109, 110, 110, 111,
    112, 112, 113, 113, 114, 114, 115, 115, 116, 117, 117, 118, 118, 119, 119, 120,
    120, 121, 121, 122, 122, 123, 123, 123, 124, 124, 125, 125, 126, 126, 127, 127,
};

typedef struct __attribute__((packed))
{
    uint8_t tremolo;
    uint8_t attack;
    uint8_t sustain_r;
    uint8_t waveform;
    uint8_t scale;
    uint8_t level;
} gm_op_t;

typedef struct __attribute__((packed))
{
    gm_op_t  mod;
    uint8_t  feedback;
    gm_op_t  car;
    uint8_t  unused;
    int16_t  base_note;
} gm_voice_t;

typedef struct __attribute__((packed))
{
    uint16_t    flags;
    uint8_t     finetune;
    uint8_t     note;
    gm_voice_t  voice[2];
} gm_inst_t;

typedef struct
{
    int instrument;
    int volume;
    int velocity; /* notes without a volume reuse the last one */
    int bend;     /* 128 = centered, 64 per semitone */
} mus_chan_t;

typedef struct
{
    int     active;
    int     mschan;
    int     note;
    int     second;
    int     playnote;
    int     velocity;
    unsigned stamp; /* when it was last keyed on or off */
    const gm_inst_t *inst;
    uint8_t b0;
} oplchan_t;

/* ================================================================
   Module state
   ================================================================ */

static gm_inst_t    genmidi[175];
static int          genmidi_ok = 0;

static opl3_chip    chip;
static oplchan_t    oplchans[OPL_VOICES];
static unsigned     oplstamp = 0;
static mus_chan_t    mchans[MUS_NCHANS];

static uint8_t     *mus_buf        = NULL;
static int          mus_bufsize    = 0;
static int          mus_pos        = 0;
static int          mus_scorestart = 0;
static int          mus_active     = 0;
static int          mus_delay      = 0;
static int          mus_samp       = 0;

static void wreg(uint16_t reg, uint8_t val)
{
    OPL3_WriteRegBuffered(&chip, reg, val);
}

static int chanreg(int ci)
{
    return (ci / 9) * 0x100 + ci % 9;
}

static int modreg(int ci)
{
    return (ci / 9) * 0x100 + modoff[ci % 9];
}

static int carreg(int ci)
{
    return (ci / 9) * 0x100 + caroff[ci % 9];
}

static void freq_to_block(float freq, int *fnum_out, int *block_out)
{
    float f;
    int   b = 0;
    /* GENMIDI notes are an octave above midi, so this is 2^21 and not 2^20 */
    f = freq * (float)(1 << 21) / 49716.0f;
    while(f > 1023.5f && b < 7) { f /= 2.0f; b++; }
    *block_out = b;
    *fnum_out  = (int)(f + 0.5f);
    if(*fnum_out > 1023) *fnum_out = 1023;
}

static int alloc_oplchan(void)
{
    int i, best;

    /* longest silent voice, so recently released notes can ring out */
    best = -1;
    for(i = 0; i < OPL_VOICES; i++)
        if(!oplchans[i].active && (best < 0 || oplchans[i].stamp < oplchans[best].stamp))
            best = i;
    if(best >= 0)
        return best;

    /* steal the oldest, second voices first */
    best = 0;
    for(i = 1; i < OPL_VOICES; i++)
    {
        if(oplchans[i].second != oplchans[best].second)
        {
            if(oplchans[i].second)
                best = i;
        }
        else if(oplchans[i].stamp < oplchans[best].stamp)
            best = i;
    }
    return best;
}

static void opl_setfreq(int ci)
{
    oplchan_t *ch = &oplchans[ci];
    float      note;
    int        fnum, block;

    note = ch->playnote + (mchans[ch->mschan].bend - 128) / 64.0f;
    if(ch->second)
        note += (ch->inst->finetune / 2 - 64) / 32.0f;

    freq_to_block(440.0f * powf(2.0f, (note - 69) / 12.0f), &fnum, &block);

    ch->b0 = (ch->b0 & 0x20) | ((block & 7) << 2) | ((fnum >> 8) & 3);
    wreg(0xA0 + chanreg(ci), fnum & 0xFF);
    wreg(0xB0 + chanreg(ci), ch->b0);
}

static void opl_setvolume(int ci)
{
    oplchan_t        *ch = &oplchans[ci];
    const gm_voice_t *gv = &ch->inst->voice[ch->second];
    int               vol, tl, modtl;

    vol = 2 * (volcurve[mchans[ch->mschan].volume] + 1);
    tl  = 63 - ((volcurve[ch->velocity] * vol) >> 9);

    wreg(0x40 + carreg(ci), (gv->car.scale & 0xC0) | tl);

    /* when both operators are audible, the modulator has to be scaled too */
    modtl = gv->mod.level & 0x3F;
    if((gv->feedback & 1) && modtl < tl)
        modtl = tl;
    wreg(0x40 + modreg(ci), (gv->mod.scale & 0xC0) | modtl);
}

static void opl_keyoff(int ci)
{
    oplchans[ci].b0 &= ~0x20;
    wreg(0xB0 + chanreg(ci), oplchans[ci].b0);
    oplchans[ci].active = 0;
    oplchans[ci].stamp  = ++oplstamp;
}

static void opl_noteon(int mschan, int note, int second, const gm_inst_t *inst)
{
    const gm_voice_t *gv = &inst->voice[second];
    oplchan_t        *ch;
    int               ci, mo, co, playnote;

    playnote = inst->note;
    if(!(inst->flags & GM_FIXED))
        playnote = (mschan == MUS_PERCCHAN ? 60 : note) + gv->base_note;
    while(playnote < 0)  playnote += 12;
    while(playnote > 95) playnote -= 12;

    ci = alloc_oplchan();
    ch = &oplchans[ci];
    mo = modreg(ci);
    co = carreg(ci);

    opl_keyoff(ci);

    ch->active   = 1;
    ch->mschan   = mschan;
    ch->note     = note;
    ch->second   = second;
    ch->playnote = playnote;
    ch->velocity = mchans[mschan].velocity;
    ch->inst     = inst;

    wreg(0x20 + mo, gv->mod.tremolo);
    wreg(0x60 + mo, gv->mod.attack);
    wreg(0x80 + mo, gv->mod.sustain_r);
    wreg(0xE0 + mo, gv->mod.waveform);

    wreg(0x20 + co, gv->car.tremolo);
    wreg(0x60 + co, gv->car.attack);
    wreg(0x80 + co, gv->car.sustain_r);
    wreg(0xE0 + co, gv->car.waveform);

    wreg(0xC0 + chanreg(ci), gv->feedback | 0x30);

    opl_setvolume(ci);
    ch->b0 |= 0x20;
    opl_setfreq(ci);
}

static void mus_noteon(int chan, int note)
{
    const gm_inst_t *inst;

    if(!genmidi_ok) return;

    if(chan == MUS_PERCCHAN)
    {
        if(note < MUS_PERCMIN || note > MUS_PERCMAX)
            return;
        inst = &genmidi[128 + note - MUS_PERCMIN];
    }
    else
        inst = &genmidi[mchans[chan].instrument & 0x7F];

    opl_noteon(chan, note, 0, inst);
    if(inst->flags & GM_2VOICE)
        opl_noteon(chan, note, 1, inst);
}

static void mus_noteoff(int chan, int note)
{
    int i;
    for(i = 0; i < OPL_VOICES; i++)
        if(oplchans[i].active && oplchans[i].mschan == chan && oplchans[i].note == note)
            opl_keyoff(i);
}

static void mus_process_events(void)
{
    uint8_t ev, etype, echan, last, b;
    int     note, ctrl, val, delay;
    int     i, safety;

    safety = 10000;
    while(mus_active && mus_pos < mus_bufsize && safety-- > 0)
    {
        ev    = mus_buf[mus_pos++];
        last  = (ev >> 7) & 1;
        etype = (ev >> 4) & 7;
        echan = ev & 0xF;

        if(mus_pos > mus_bufsize - 2 && etype < 5) break;

        switch(etype)
        {
        case 0:
            note = mus_buf[mus_pos++] & 0x7F;
            mus_noteoff(echan, note);
            break;
        case 1:
            b    = mus_buf[mus_pos++];
            note = b & 0x7F;
            if(b & 0x80) mchans[echan].velocity = mus_buf[mus_pos++] & 0x7F;
            mus_noteon(echan, note);
            break;
        case 2:
            mchans[echan].bend = mus_buf[mus_pos++];
            for(i = 0; i < OPL_VOICES; i++)
                if(oplchans[i].active && oplchans[i].mschan == echan)
                    opl_setfreq(i);
            break;
        case 3:
            b = mus_buf[mus_pos++];
            if(b == 10 || b == 11)
                for(i = 0; i < OPL_VOICES; i++)
                    if(oplchans[i].active && oplchans[i].mschan == echan)
                        opl_keyoff(i);
            break;
        case 4:
            ctrl = mus_buf[mus_pos++];
            val  = mus_buf[mus_pos++];
            if(ctrl == 0)      mchans[echan].instrument = val;
            else if(ctrl == 3)
            {
                mchans[echan].volume = val & 0x7F;
                for(i = 0; i < OPL_VOICES; i++)
                    if(oplchans[i].active && oplchans[i].mschan == echan)
                        opl_setvolume(i);
            }
            break;
        case 5: /* end of measure */
            break;
        default:
            mus_pos = mus_scorestart;
            break;
        }

        if(last)
        {
            delay = 0;
            do {
                if(mus_pos >= mus_bufsize) break;
                b     = mus_buf[mus_pos++];
                delay = delay * 128 + (b & 0x7F);
            } while(b & 0x80);
            mus_delay = delay;
            return;
        }
    }
}

void mus_init(void)
{
    lumpinfo_t *lump;
    int         i;

    lump = wad_findlump("GENMIDI", true);
    if(!lump || lump->size < 8 + 175 * (int)sizeof(gm_inst_t))
    {
        printf("[mus] GENMIDI not found\n");
        return;
    }
    if(memcmp(lump->cache, "#OPL_II#", 8) != 0)
    {
        printf("[mus] GENMIDI bad magic\n");
        wad_decache(lump);
        return;
    }
    memcpy(genmidi, (uint8_t*)lump->cache + 8, 175 * sizeof(gm_inst_t));
    wad_decache(lump);
    genmidi_ok = 1;
    printf("[mus] GENMIDI loaded\n");

    OPL3_Reset(&chip, MUS_SRATE);
    wreg(0x105, 0x01); /* OPL3 mode, for the second bank of voices */
    wreg(0x01, 0x20);  /* enable OPL2 waveform select */

    for(i = 0; i < OPL_VOICES; i++)
        oplchans[i].active = 0;
}

void mus_startlmp(lumpinfo_t* lump)
{
    int i;

    uint16_t scorestart;

    if(!lump || !genmidi_ok)
        return;

    wad_cache(lump);

    SDL_LockAudioDevice(audiodev);

    free(mus_buf);
    mus_buf = NULL;
    mus_active = 0;

    for(i = 0; i < OPL_VOICES; i++)
        opl_keyoff(i);

    mus_buf = malloc(lump->size);
    if(!mus_buf)
    {
        wad_decache(lump);
        SDL_UnlockAudioDevice(audiodev);
        return;
    }
    memcpy(mus_buf, lump->cache, lump->size);
    mus_bufsize = lump->size;
    wad_decache(lump);

    if(mus_bufsize < 8 || memcmp(mus_buf, "MUS\x1a", 4) != 0)
    {
        printf("[mus] bad MUS header for %s\n", lump->name);
        free(mus_buf);
        mus_buf = NULL;
        SDL_UnlockAudioDevice(audiodev);
        return;
    }

    scorestart = *(uint16_t*)(mus_buf + 6);
    mus_scorestart = scorestart;
    mus_pos = scorestart;
    mus_delay = 0;
    mus_samp = 0;

    for(i = 0; i < MUS_NCHANS; i++)
    {
        mchans[i].instrument = 0;
        mchans[i].volume = 100;
        mchans[i].velocity = 100;
        mchans[i].bend = 128;
    }

    mus_active = 1;
    mus_process_events();

    SDL_UnlockAudioDevice(audiodev);
}

void mus_start(int episode, int map)
{
    char        name[9];
    lumpinfo_t *lump;

    snprintf(name, sizeof(name), "D_E%dM%d", episode, map);
    lump = wad_findlump(name, true);
    if(!lump)
    {
        printf("[mus] lump %s not found\n", name);
        return;
    }

    mus_startlmp(lump);
}

void mus_mixbuf(int32_t *lbuf, int32_t *rbuf, int n)
{
    int16_t oplsamp[2];
    int i;

    if(!mus_active) return;

    for(i = 0; i < n; i++)
    {
        mus_samp++;
        if(mus_samp >= SPT)
        {
            mus_samp = 0;
            if(mus_delay > 0) mus_delay--;
            if(mus_delay == 0) mus_process_events();
        }

        OPL3_GenerateResampled(&chip, oplsamp);

        lbuf[i] += oplsamp[0] * (float) options_musvol / VOLUME_MAX;
        rbuf[i] += oplsamp[1] * (float) options_musvol / VOLUME_MAX;
    }
}
