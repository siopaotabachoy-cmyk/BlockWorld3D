#pragma once
#include <3ds.h>
#include <cmath>
#include <cstring>
#include "sfx.h"

// Original title tune, made in code: soft piano and warm pads in a slow, calm style
#define RATE 16000
#define BEAT (RATE * 5 / 6)      // 72 beats per minute
#define SONG_LEN (BEAT * 48)     // 40 seconds, then it loops

static float waveTab[1024];
// kind 0 = piano (quick touch, long fade), 1 = pad (swells in and out). at = beat, note = MIDI number
static void addNote(short *out, float at, float beats, int note, int vol, int kind) {
    const float step = 440.0f * powf(2.0f, (note - 69) / 12.0f) / RATE * 1024;
    const int start = (int)(at * BEAT), len = (int)(beats * BEAT);
    const float drop = expf(-2.2f / RATE); // how fast a piano note dies away
    float phase = 0, ring = 1;
    for (int i = 0; i < len; i++) {
        const int k = (int)phase;
        float env, v = waveTab[k & 1023];
        if (kind == 0) {
            env = (i < 120 ? i / 120.0f : 1) * ring * (len - i < 2000 ? (len - i) / 2000.0f : 1);
            v += 0.35f * ring * waveTab[(k * 2) & 1023] + 0.12f * ring * ring * waveTab[(k * 3) & 1023];
            ring *= drop;
        } else {
            const float t = (float)i / len;
            env = 4 * t * (1 - t);
            v += 0.2f * waveTab[(k * 2) & 1023];
        }
        short &o = out[(start + i) % SONG_LEN]; // tails wrap to the start, so the loop has no gap
        const int mixed = o + (int)(v * env * vol);
        o = mixed > 32000 ? 32000 : mixed < -32000 ? -32000 : mixed;
        phase += step;
        if (phase >= 1024) phase -= 1024;
    }
}
static void makeSong(short *out) {
    memset(out, 0, SONG_LEN * sizeof(short));
    for (int i = 0; i < 1024; i++) waveTab[i] = sinf(i * 6.2831853f / 1024);
    // 12 bars: Fmaj7 Em7 Dm7 Cmaj7, twice, then Bbmaj7 Am7 Gsus G
    const int chords[12][4] = {{41,57,60,64}, {40,55,59,62}, {38,53,57,60}, {36,52,55,59},
                               {41,57,60,64}, {40,55,59,62}, {38,53,57,60}, {36,52,55,59},
                               {34,53,57,62}, {33,52,55,60}, {31,50,55,60}, {31,50,55,59}};
    // melody: beat, note. lots of space, like a quiet afternoon
    const float tune[][2] = {{1,76}, {2,72}, {3.5f,69}, {5,71}, {7,74}, {9,72}, {10,69}, {11,65}, {13,67}, {14.5f,71},
                             {17,76}, {18,79}, {19,81}, {21,79}, {22.5f,74}, {25,77}, {26,76}, {27,72}, {29,71}, {30,67},
                             {33,74}, {34,77}, {35.5f,81}, {37,79}, {38,76}, {41,72}, {43,74}, {45,71}, {46.5f,67}};
    for (int bar = 0; bar < 12; bar++) {
        for (int n = 1; n < 4; n++) addNote(out, bar * 4, 4.6f, chords[bar][n], 1500, 1);
        addNote(out, bar * 4, 4, chords[bar][0], 3200, 0);
        for (int n = 1; n < 4; n++) addNote(out, bar * 4 + n * 0.5f + 0.5f, 2.5f, chords[bar][n], 1700, 0); // rolling chord
    }
    for (const auto &m : tune) {
        addNote(out, m[0], 3, (int)m[1], 5200, 0);
        addNote(out, m[0] + 0.75f, 2, (int)m[1], 1300, 0); // soft echo
    }
}

static short *songData = nullptr;
static ndspWaveBuf songBuf;

// Does nothing if the DSP firmware is missing, so the game still runs silently
static void startMusic() {
    if (R_FAILED(ndspInit())) return;
    songData = (short *)linearAlloc(SONG_LEN * sizeof(short));
    if (!songData) { ndspExit(); return; }
    makeSong(songData);
    DSP_FlushDataCache(songData, SONG_LEN * sizeof(short));
    ndspChnReset(0);
    ndspChnSetRate(0, RATE);
    ndspChnSetFormat(0, NDSP_FORMAT_MONO_PCM16);
    memset(&songBuf, 0, sizeof(songBuf));
    songBuf.data_vaddr = songData;
    songBuf.nsamples = SONG_LEN;
    songBuf.looping = true;
    ndspChnWaveBufAdd(0, &songBuf);
    startSfx();
}
static void pauseMusic(bool paused) {
    if (songData) ndspChnSetPaused(0, paused);
}
static void stopMusic() {
    if (!songData) return;
    ndspChnWaveBufClear(0);
    ndspExit();
    linearFree(songData);
    freeSfx();
    songData = nullptr;
}
