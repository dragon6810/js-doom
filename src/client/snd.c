#include "snd.h"

#include <SDL.h>
#include <math.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include "connection.h"
#include "doommath.h"
#include "level.h"
#include "mus.h"
#include "options.h"
#include "packets.h"
#include "snd.h"
#include "wad.h"

#define SND_CHANNELS   16
#define SND_FREQ       44100
#define SND_CLIPDIST   1200.0f
#define SND_CLOSEDIST  160.0f

typedef struct
{
    int16_t *samples;
    int nsamples;
} sndcache_t;

typedef struct
{
    bool active;
    const int16_t *samples;
    int nsamples;
    int pos;
    float leftvol;
    float rightvol;
    bool hasedict;
    int edict;
    float srcx, srcy;
    int priority;
    bool local;
} sndchan_t;

static sndcache_t cache[NUMSFX];
static sndchan_t channels[SND_CHANNELS];

static float listenerx, listenery;
static angle_t listenerang;

SDL_AudioDeviceID audiodev;

static void audiocallback(void *udata, uint8_t *stream, int len)
{
    static int32_t lbuf[2048], rbuf[2048];
    int i, s, n;
    int16_t *out = (int16_t*)stream;
    sndchan_t *ch;

    n = len / 4;

    memset(lbuf, 0, n * sizeof(int32_t));
    memset(rbuf, 0, n * sizeof(int32_t));

    for(i=0; i<SND_CHANNELS; i++)
    {
        ch = &channels[i];
        if(!ch->active) continue;
        for(s=0; s<n; s++)
        {
            if(ch->pos >= ch->nsamples) { ch->active = false; break; }
            lbuf[s] += (int32_t)(ch->samples[ch->pos] * ch->leftvol * options_sfxvol / VOLUME_MAX);
            rbuf[s] += (int32_t)(ch->samples[ch->pos] * ch->rightvol * options_sfxvol / VOLUME_MAX);
            ch->pos++;
        }
    }

    mus_mixbuf(lbuf, rbuf, n);

    for(s=0; s<n; s++)
    {
        int32_t l = lbuf[s], r = rbuf[s];
        if(l >  32767) l =  32767;
        if(l < -32768) l = -32768;
        if(r >  32767) r =  32767;
        if(r < -32768) r = -32768;
        out[s*2+0] = (int16_t)l;
        out[s*2+1] = (int16_t)r;
    }
}

static void decodesound(int sfxid)
{
    snddef_t *def;
    lumpinfo_t *lump;
    uint8_t *data;
    int i, linkid, rawcount, outcount;
    int srcfreq;
    float ratio;
    int16_t *out;
    int src;

    if(cache[sfxid].samples)
        return;

    def = &sounds[sfxid];

    if(def->link)
    {
        linkid = (int)(def->link - sounds);
        decodesound(linkid);
        cache[sfxid].samples  = cache[linkid].samples;
        cache[sfxid].nsamples = cache[linkid].nsamples;
        return;
    }

    lump = def->lump;
    if(!lump || lump->size < 25)
        return;

    wad_cache(lump);
    data = (uint8_t*)lump->cache;

    srcfreq  = *(uint16_t*)(data + 2);
    rawcount = *(uint32_t*)(data + 4);
    rawcount = MIN(rawcount, lump->size - 24);

    ratio    = (float)SND_FREQ / (float)srcfreq;
    outcount = (int)(rawcount * ratio);

    out = malloc(outcount * sizeof(int16_t));
    for(i=0; i<outcount; i++)
    {
        src = (int)(i / ratio);
        if(src >= rawcount) src = rawcount - 1;
        out[i] = ((int16_t)data[24 + src] - 128) * 256;
    }

    cache[sfxid].samples  = out;
    cache[sfxid].nsamples = outcount;

    wad_decache(lump);
}

void snd_init(void)
{
    SDL_AudioSpec want, got;

    memset(&want, 0, sizeof(want));
    want.freq     = SND_FREQ;
    want.format   = AUDIO_S16;
    want.channels = 2;
    want.samples  = 512;
    want.callback = audiocallback;

    audiodev = SDL_OpenAudioDevice(NULL, 0, &want, &got, 0);
    SDL_PauseAudioDevice(audiodev, 0);
}

static void calcsepvol(float srcx, float srcy, float *lv, float *rv)
{
    float dx, dy, dist, vol, sep;
    angle_t ang;

    dx = srcx - listenerx;
    dy = srcy - listenery;
    dist = sqrtf(dx*dx + dy*dy);

    if(dist >= SND_CLIPDIST)
    {
        *lv = *rv = 0;
        return;
    }

    vol = (dist <= SND_CLOSEDIST) ? 1.0f
        : (SND_CLIPDIST - dist) / (SND_CLIPDIST - SND_CLOSEDIST);

    ang = ANGATAN2(dy, dx) - listenerang;
    sep = 0.5f - ANGSIN(ang) * 0.375f;

    *lv = vol * (1.0f - sep);
    *rv = vol * sep;
}

static void startchannel(int sfxid, bool hasedict, int edict, float x, float y, bool local)
{
    int i, newpri;
    sndchan_t *ch, *lowest;
    float lv, rv;

    if(!cache[sfxid].samples)
        return;

    newpri = sounds[sfxid].priority;

    if(local || (hasedict && edict == serverconn.edict))
        lv = rv = 1.0f;
    else
    {
        if(hasedict)
        {
            x = mobjs[edict].info.x;
            y = mobjs[edict].info.y;
        }
        calcsepvol(x, y, &lv, &rv);
    }

    SDL_LockAudioDevice(audiodev);

    if(hasedict)
    {
        for(i=0; i<SND_CHANNELS; i++)
        {
            if(channels[i].active && channels[i].hasedict && channels[i].edict == edict)
            {
                channels[i].active = false;
                break;
            }
        }
    }

    ch = NULL;
    lowest = NULL;
    for(i=0; i<SND_CHANNELS; i++)
    {
        if(!channels[i].active) { ch = &channels[i]; break; }
        if(!lowest || channels[i].priority < lowest->priority)
            lowest = &channels[i];
    }
    if(!ch)
    {
        if(newpri < lowest->priority)
        {
            SDL_UnlockAudioDevice(audiodev);
            return;
        }
        ch = lowest;
    }

    ch->active = true;
    ch->samples = cache[sfxid].samples;
    ch->nsamples = cache[sfxid].nsamples;
    ch->pos = 0;
    ch->leftvol = lv;
    ch->rightvol = rv;
    ch->hasedict = hasedict;
    ch->edict = edict;
    ch->srcx = x;
    ch->srcy = y;
    ch->priority = newpri;
    ch->local = local;

    SDL_UnlockAudioDevice(audiodev);
}

void snd_playsoundedict(int sfxid, int edict)
{
    decodesound(sfxid);
    if(!cache[sfxid].samples)
        return;
    startchannel(sfxid, true, edict, 0, 0, false);
}

void snd_playsoundpos(int sfxid, float x, float y)
{
    decodesound(sfxid);
    if(!cache[sfxid].samples)
        return;
    startchannel(sfxid, false, -1, x, y, false);
}

void snd_playsoundlocal(int sfxid)
{
    decodesound(sfxid);
    if(!cache[sfxid].samples)
        return;
    startchannel(sfxid, false, -1, 0, 0, true);
}

void snd_update(float lx, float ly, angle_t lang)
{
    int i;
    sndchan_t *ch;
    float x, y, lv, rv;

    listenerx   = lx;
    listenery   = ly;
    listenerang = lang;

    SDL_LockAudioDevice(audiodev);
    for(i=0; i<SND_CHANNELS; i++)
    {
        ch = &channels[i];
        if(!ch->active || ch->local || (ch->hasedict && ch->edict == serverconn.edict))
            continue;

        x = ch->srcx;
        y = ch->srcy;
        if(ch->hasedict)
        {
            x = mobjs[ch->edict].info.x;
            y = mobjs[ch->edict].info.y;
        }
        calcsepvol(x, y, &lv, &rv);
        ch->leftvol  = lv;
        ch->rightvol = rv;
    }
    SDL_UnlockAudioDevice(audiodev);
}

// stubs — special.c is compiled client-side but never triggers door sounds there
void snd_queueedict(int sfxid, int edict) {}
void snd_queuepos(int sfxid, float x, float y) {}
