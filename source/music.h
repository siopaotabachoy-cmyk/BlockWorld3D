#pragma once
#include <3ds.h>
#include <cmath>
#include <cstring>
#include "sfx.h"

// Original title tune, generated in code (no music file needed)
#define RATE 22050
#define BEAT (RATE / 2)          // 120 beats per minute
#define SONG_LEN (BEAT * 32)     // 16 seconds, then it loops

// adds one soft note (triangle wave that fades out), note = MIDI number
static void addNote(short *out, int beat, int beats, int note, int vol) {
    float step = 440.0f * powf(2.0f, (note - 69) / 12.0f) / RATE, phase = 0;
    int start = beat * BEAT, len = beats * BEAT;
    for (int i = 0; i < len; i++) {
        float attack = i < 400 ? i / 400.0f : 1, fade = 1 - (float)i / len;
        float tri = 4 * fabsf(phase - 0.5f) - 1;
        out[start + i] += (short)(tri * attack * fade * fade * vol);
        phase += step;
        if (phase >= 1) phase -= 1;
    }
}
static void makeSong(short *out) {
    memset(out, 0, SONG_LEN * sizeof(short));
    const int melody[32] = {76,0,79,76, 74,0,72,0, 69,72,76,0, 74,0,0,0,
                            76,0,79,81, 79,0,76,0, 74,76,74,71, 72,0,0,0};
    const int chords[8][3] = {{48,55,64}, {45,52,60}, {41,48,57}, {43,50,59},
                              {48,55,64}, {45,52,60}, {43,50,59}, {48,55,64}};
    for (int i = 0; i < 32; i++)
        if (melody[i]) addNote(out, i, (i < 31 && !melody[i + 1]) ? 2 : 1, melody[i], 7000);
    for (int bar = 0; bar < 8; bar++)
        for (int b = 0; b < 4; b++)
            addNote(out, bar * 4 + b, 1, chords[bar][b == 3 ? 1 : b], 3500);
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
