#pragma once
#include <3ds.h>
#include <cmath>
#include <cstring>

// Sound effects generated in code. Music uses channel 0, each effect gets its own channel after it
enum { SFX_BREAK, SFX_PLACE, SFX_EAT, SFX_COIN, SFX_CRAFT, SFX_HURT, SFX_COUNT };
#define SFX_RATE 22050
#define SFX_LEN (SFX_RATE / 4)   // room for up to a quarter second each

static short *sfxData = nullptr;
static ndspWaveBuf sfxBuf[SFX_COUNT];

// call only after ndspInit() worked
static void startSfx() {
    sfxData = (short *)linearAlloc(SFX_COUNT * SFX_LEN * sizeof(short));
    if (!sfxData) return;
    //                  break  place   eat  coin  craft  hurt
    const float from[] = { 220,   330,  180,  988,   523,  300};  // starting pitch
    const float to[]   = {  80,   180,  140, 1319,  1047,   90};  // ending pitch
    const float grit[] = {0.8f, 0.15f, 0.6f,    0,     0, 0.2f};  // how much noise
    const float secs[] = {0.12f, 0.08f, 0.24f, 0.18f, 0.22f, 0.2f};
    unsigned noise = 1;
    for (int s = 0; s < SFX_COUNT; s++) {
        short *out = sfxData + s * SFX_LEN;
        int len = (int)(secs[s] * SFX_RATE);
        float phase = 0, hiss = 0;
        for (int i = 0; i < len; i++) {
            float t = (float)i / len;
            // coin and craft jump between notes, the others slide
            float freq = s == SFX_COIN ? (t < 0.3f ? from[s] : to[s])
                       : s == SFX_CRAFT ? from[s] * (t < 0.33f ? 1 : t < 0.66f ? 1.26f : 2)
                       : from[s] + (to[s] - from[s]) * t;
            phase += freq / SFX_RATE;
            if (phase >= 1) phase -= 1;
            noise = noise * 1103515245u + 12345u;
            if (i % 4 == 0) hiss = (int)((noise >> 16) & 255) / 128.0f - 1;
            float tri = 4 * fabsf(phase - 0.5f) - 1;
            float fade = (1 - t) * (i < 100 ? i / 100.0f : 1);
            if (s == SFX_EAT) fade *= fabsf(sinf(t * 9.42f));       // three munches
            out[i] = (short)((tri * (1 - grit[s]) + hiss * grit[s]) * fade * 9000);
        }
        DSP_FlushDataCache(out, len * sizeof(short));
        ndspChnReset(s + 1);
        ndspChnSetRate(s + 1, SFX_RATE);
        ndspChnSetFormat(s + 1, NDSP_FORMAT_MONO_PCM16);
        memset(&sfxBuf[s], 0, sizeof(ndspWaveBuf));
        sfxBuf[s].data_vaddr = out;
        sfxBuf[s].nsamples = len;
    }
}
// does nothing if sound could not start
static void playSfx(int s) {
    if (!sfxData) return;
    ndspChnWaveBufClear(s + 1);
    sfxBuf[s].status = NDSP_WBUF_FREE;
    ndspChnWaveBufAdd(s + 1, &sfxBuf[s]);
}
// call after ndspExit()
static void freeSfx() {
    if (sfxData) linearFree(sfxData);
    sfxData = nullptr;
}
