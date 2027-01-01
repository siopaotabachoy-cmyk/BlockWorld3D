#pragma once
#include <3ds.h>
#include <cmath>
#include <cstring>
#include "eatsound.h"
#include "amethystsound.h"
#include "stepsound.h"
#include "villagersound.h"
#include "splashsound.h"

// Sound effects generated in code. Music uses channel 0, each effect gets its own channel after it
enum { SFX_BREAK, SFX_PLACE, SFX_EAT, SFX_COIN, SFX_CRAFT, SFX_HURT, SFX_THUNDER, SFX_PAT, SFX_FIRE, SFX_VILLAGER, SFX_FIREWORK, SFX_CHIME, SFX_AMETPLACE, SFX_AMETBREAK, SFX_AMETSTEP, SFX_BELL, SFX_SPLASH, SFX_SWIM, SFX_COUNT };
#define SFX_RATE 22050
#define SFX_LEN (SFX_RATE * 3 / 2) // room for up to 1.5 seconds each
#define RAIN_CH (SFX_COUNT + 1)

static short *sfxData = nullptr;
static ndspWaveBuf sfxBuf[SFX_COUNT];
static short *rainData = nullptr;
static ndspWaveBuf rainBuf;
static int rainNow = 0; // 0 = quiet, 1 = rain, 2 = storm
static int musicVol = 3, sfxVol = 3; // 0 = off, 3 = full

// Footsteps: recorded, three takes so it never repeats exactly. Only grass uses them, other ground is made in code
enum { STEP_GRASS, STEP_STONE, STEP_WOOD, STEP_SAND, STEP_SOFT, STEP_KINDS };
#define STEP_TAKES 3
#define STEP_LEN STEP_PCM_LEN
#define STEP_CH (RAIN_CH + 1)
static short *stepData = nullptr;
static ndspWaveBuf stepBuf[STEP_KINDS * STEP_TAKES];

#define SYNTH_LEN (SFX_RATE * 16 / 100) // the made-up steps are shorter than the recorded one
static void makeStep(short *out, int kind, int take) {
    //                    grass  stone  wood   sand   soft
    const float bright[] = {0.35f, 0.60f, 0.16f, 0.75f, 0.07f}; // how sharp the noise is
    const float grain[]  = {0.80f, 0.25f, 0.10f, 0.55f, 0.15f}; // how crunchy
    const float decay[]  = {3.0f,  7.0f,  6.0f,  2.2f,  4.0f};  // how fast it dies
    const float knock[]  = {0,     0.15f, 0.65f, 0,     0};     // hollow tone, for wood
    const float loud[]   = {9000,  8000,  10000, 6000,  9000};
    unsigned noise = 1234u + kind * 977u + take * 7919u;
    float low = 0, base = 0, bit = 1, phase = 0;
    for (int i = 0; i < SYNTH_LEN; i++) {
        float t = (float)i / SYNTH_LEN;
        noise = noise * 1103515245u + 12345u;
        float white = (int)((noise >> 16) & 255) / 128.0f - 1;
        low += (white - low) * bright[kind];
        base += (low - base) * 0.03f; // takes out the rumble
        if (i % 110 == 0) bit = 1 - grain[kind] * ((noise >> 8 & 255) / 255.0f); // little crunches
        phase += (150.0f + take * 14) * (1 - t * 0.4f) / SFX_RATE;
        float env = powf(1 - t, decay[kind]) * (i < 90 ? i / 90.0f : 1);
        float s = (low - base) * bit * (1 - knock[kind]) * 1.6f + sinf(phase * 6.2831853f) * knock[kind];
        if (s > 1) s = 1;
        if (s < -1) s = -1;
        out[i] = (short)(s * env * loud[kind]);
    }
}
static void chanVol(int ch, float v) {
    float mix[12] = {0};
    mix[0] = mix[1] = v;
    ndspChnSetMix(ch, mix);
}
static void applyVolume() {
    if (!sfxData) return;
    chanVol(0, musicVol / 3.0f);
    for (int s = 0; s < SFX_COUNT; s++) chanVol(s + 1, sfxVol / 3.0f);
    if (rainData) chanVol(RAIN_CH, (rainNow == 2 ? 0.8f : 0.45f) * sfxVol / 3.0f);
}
// call only after ndspInit() worked
static void startSfx() {
    sfxData = (short *)linearAlloc(SFX_COUNT * SFX_LEN * sizeof(short));
    if (!sfxData) return;
    //                  break  place   eat  coin  craft  hurt
    const float from[] = { 220,   330,  180,  988,   523,  300,   90,  240, 200, 200, 100, 1568, 100, 100, 100, 100, 100, 100};  // starting pitch
    const float to[]   = {  80,   180,  140, 1319,  1047,   90,   35,  140, 100, 100, 40, 1568, 100, 100, 100, 100, 100, 100};  // ending pitch
    const float grit[] = {0.8f, 0.15f, 0.6f,    0,     0, 0.2f, 0.85f, 0.35f, 1.0f, 0, 1.0f, 0, 0, 0, 0, 0, 0, 0};  // how much noise
    const float secs[] = {0.12f, 0.08f, 0.24f, 0.18f, 0.22f, 0.2f, 1.4f, 0.09f, 1.0f, 0.1f, 1.2f, 0.7f, 0.7f, 1.3f, 1.5f, 1.5f, 0.8f, 0.45f};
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
            if (i % (s == SFX_THUNDER ? 24 : 4) == 0) hiss = (int)((noise >> 16) & 255) / 128.0f - 1;
            float tri = 4 * fabsf(phase - 0.5f) - 1;
            float fade = (1 - t) * (i < 100 ? i / 100.0f : 1);
            if (s == SFX_EAT) fade *= fabsf(sinf(t * 9.42f));       // three munches
            if (s == SFX_FIRE) fade = (i / 1100 * 7) % 5 == 0 ? 0.5f * (1 - (i % 1100) / 1100.0f) : 0.04f; // pops over a low hiss
            out[i] = (short)((tri * (1 - grit[s]) + hiss * grit[s]) * fade * 9000);
        }
        if (s == SFX_EAT) { len = EAT_LEN; memcpy(out, eatPcm, sizeof(eatPcm)); } // recorded sound
        if (s == SFX_AMETPLACE) { len = AMETHYST_LEN; memcpy(out, amethystPcm, sizeof(amethystPcm)); }
        if (s == SFX_AMETBREAK) { len = AMETBREAK_LEN; memcpy(out, amethystBreakPcm, sizeof(amethystBreakPcm)); }
        if (s == SFX_AMETSTEP) { len = AMETSTEP_LEN; memcpy(out, amethystStepPcm, sizeof(amethystStepPcm)); }
        if (s == SFX_VILLAGER) { len = VILLAGER_LEN; memcpy(out, villagerPcm, sizeof(villagerPcm)); }
        if (s == SFX_FIREWORK) { // a boom, then crackles
            float low = 0;
            for (int i = 0; i < len; i++) {
                float t = (float)i / len;
                noise = noise * 1103515245u + 12345u;
                float white = (int)((noise >> 16) & 255) / 128.0f - 1;
                low += (white - low) * 0.12f;
                float v = low * 2.2f * expf(-9 * t);
                if (t > 0.25f && (noise >> 7) % 260 < 3) v += white * (1 - t);
                if (v > 1) v = 1;
                if (v < -1) v = -1;
                out[i] = (short)(v * 14000 * (i < 100 ? i / 100.0f : 1));
            }
        }
        if (s == SFX_CHIME) // crystal bell: a few high notes that ring and fade
            for (int i = 0; i < len; i++) {
                float t = (float)i / SFX_RATE, v = 0;
                const float note[3] = {1568, 2349, 3136};
                for (int k = 0; k < 3; k++)
                    if (t > k * 0.04f) v += sinf(6.2831853f * note[k] * (t - k * 0.04f)) * expf(-6 * (t - k * 0.04f));
                out[i] = (short)(v * 3200 * (1 - (float)i / len));
            }
        if (s == SFX_BELL) // a church bell: one low clang whose high notes die first
            for (int i = 0; i < len; i++) {
                float t = (float)i / SFX_RATE, v = 0;
                const float note[4] = {523, 1046, 1255, 1569}, loud[4] = {1.0f, 0.6f, 0.45f, 0.3f};
                for (int k = 0; k < 4; k++) v += sinf(6.2831853f * note[k] * t) * loud[k] * expf(-(2.0f + k) * t);
                out[i] = (short)(v * 6000 * (1 - (float)i / len) * (i < 40 ? i / 40.0f : 1));
            }
        if (s == SFX_SPLASH || s == SFX_SWIM) { // water: soft rushing noise with little bubbles popping
            const bool big = s == SFX_SPLASH;
            float low = 0, base = 0, pop = 0, at = 0, tone = 500;
            for (int i = 0; i < len; i++) {
                float t = (float)i / len;
                noise = noise * 1103515245u + 12345u;
                float white = (int)((noise >> 16) & 255) / 128.0f - 1;
                low += (white - low) * (big ? 0.45f * (1 - t) + 0.08f : 0.18f);
                base += (low - base) * 0.03f;
                // a splash hits hard and dies away, a swim stroke swells and fades
                const float env = big ? (i < 150 ? i / 150.0f : 1) * powf(1 - t, 2.5f) : powf(sinf(3.14159f * t), 2);
                if ((noise >> 9) % (big ? 500 : 900) == 0) pop = 1, at = 0, tone = 350 + (noise >> 5) % 700;
                at += tone * (1 + pop) / SFX_RATE; // bubbles rise in pitch
                pop *= 0.996f;
                float v = (low - base) * env * (big ? 2.0f : 1.4f) + sinf(at * 6.2831853f) * pop * (1 - t) * 0.25f;
                if (v > 1) v = 1;
                if (v < -1) v = -1;
                out[i] = (short)(v * (big ? 13000 : 7000));
            }
        }
        if (s == SFX_SPLASH) { len = SPLASH_LEN; memcpy(out, splashPcm, sizeof(splashPcm)); } // recorded sound
        DSP_FlushDataCache(out, len * sizeof(short));
        ndspChnReset(s + 1);
        ndspChnSetRate(s + 1, SFX_RATE);
        ndspChnSetFormat(s + 1, NDSP_FORMAT_MONO_PCM16);
        memset(&sfxBuf[s], 0, sizeof(ndspWaveBuf));
        sfxBuf[s].data_vaddr = out;
        sfxBuf[s].nsamples = len;
    }
    stepData = (short *)linearAlloc(STEP_KINDS * STEP_TAKES * STEP_LEN * sizeof(short));
    if (stepData) {
        ndspChnReset(STEP_CH);
        ndspChnSetRate(STEP_CH, SFX_RATE);
        ndspChnSetFormat(STEP_CH, NDSP_FORMAT_MONO_PCM16);
        for (int i = 0; i < STEP_KINDS * STEP_TAKES; i++) {
            short *out = stepData + i * STEP_LEN;
            memset(out, 0, STEP_LEN * sizeof(short));
            if (i / STEP_TAKES == STEP_GRASS) memcpy(out, stepPcm[i % STEP_TAKES], sizeof(stepPcm[0]));
            else makeStep(out, i / STEP_TAKES, i % STEP_TAKES);
            DSP_FlushDataCache(out, STEP_LEN * sizeof(short));
            memset(&stepBuf[i], 0, sizeof(ndspWaveBuf));
            stepBuf[i].data_vaddr = out;
            stepBuf[i].nsamples = STEP_LEN;
        }
    }
    rainData = (short *)linearAlloc(SFX_RATE * sizeof(short)); // one second of hiss, looped
    if (!rainData) return;
    float soft = 0;
    for (int i = 0; i < SFX_RATE; i++) {
        noise = noise * 1103515245u + 12345u;
        soft += ((int)((noise >> 16) & 255) - 128 - soft) * 0.45f;
        rainData[i] = (short)(soft * 28);
    }
    DSP_FlushDataCache(rainData, SFX_RATE * sizeof(short));
    ndspChnReset(RAIN_CH);
    ndspChnSetRate(RAIN_CH, SFX_RATE);
    ndspChnSetFormat(RAIN_CH, NDSP_FORMAT_MONO_PCM16);
    memset(&rainBuf, 0, sizeof(rainBuf));
    rainBuf.data_vaddr = rainData;
    rainBuf.nsamples = SFX_RATE;
    rainBuf.looping = true;
}
// does nothing if sound could not start
static void playSfx(int s) {
    if (!sfxData) return;
    ndspChnWaveBufClear(s + 1);
    sfxBuf[s].status = NDSP_WBUF_FREE;
    ndspChnWaveBufAdd(s + 1, &sfxBuf[s]);
}
static void stopSfx(int s) {
    if (sfxData) ndspChnWaveBufClear(s + 1);
}
static void playStep(int kind) {
    if (!stepData) return;
    static int take = 0;
    take = (take + 1) % STEP_TAKES;
    int i = kind * STEP_TAKES + take;
    ndspChnWaveBufClear(STEP_CH);
    chanVol(STEP_CH, sfxVol / 3.0f); // follows the "Sounds" setting
    stepBuf[i].status = NDSP_WBUF_FREE;
    ndspChnWaveBufAdd(STEP_CH, &stepBuf[i]);
}
static void setRain(int level) {
    if (!rainData || level == rainNow) return;
    if (!level) ndspChnWaveBufClear(RAIN_CH);
    else {
        chanVol(RAIN_CH, (level == 2 ? 0.8f : 0.45f) * sfxVol / 3.0f);
        if (!rainNow) { rainBuf.status = NDSP_WBUF_FREE; ndspChnWaveBufAdd(RAIN_CH, &rainBuf); }
    }
    rainNow = level;
}
// call after ndspExit()
static void freeSfx() {
    if (sfxData) linearFree(sfxData);
    sfxData = nullptr;
    if (stepData) linearFree(stepData);
    stepData = nullptr;
    if (rainData) linearFree(rainData);
    rainData = nullptr;
    rainNow = 0;
}
