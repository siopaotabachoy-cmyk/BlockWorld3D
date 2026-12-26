#pragma once
// Pause menu: START in a world. Include after sfx.h and citro2d

#define SETTINGS_FILE "sdmc:/3ds/BlockWorld3D/settings.bin"
static int lookSpeed = 2; // 1 slow, 2 normal, 3 fast

static void loadSettings() {
    int in[3];
    if (FILE *f = fopen(SETTINGS_FILE, "rb")) {
        if (fread(in, sizeof(in), 1, f) == 1 && in[0] >= 0 && in[0] <= 3 && in[1] >= 0 && in[1] <= 3 && in[2] >= 1 && in[2] <= 3) {
            musicVol = in[0]; sfxVol = in[1]; lookSpeed = in[2];
        }
        fclose(f);
    }
    applyVolume();
}
static void saveSettings() {
    int out[3] = {musicVol, sfxVol, lookSpeed};
    if (FILE *f = fopen(SETTINGS_FILE, "wb")) {
        fwrite(out, sizeof(out), 1, f);
        fclose(f);
    }
}
// returns true for Save & Quit
static bool runPause(C3D_RenderTarget *top, C3D_RenderTarget *bottom) {
    C2D_TextBuf tb = C2D_TextBufNew(256);
    auto text = [&](const char *s, float x, float y) {
        C2D_Text t;
        C2D_TextBufClear(tb);
        C2D_TextParse(&t, tb, s);
        C2D_DrawText(&t, C2D_WithColor, x, y, 0, 0.55f, 0.55f, C2D_Color32(255, 255, 255, 255));
    };
    const char *vols[4] = {"Off", "Low", "Medium", "High"}, *looks[3] = {"Slow", "Normal", "Fast"};
    bool quit = false;
    int sel = 0;
    setRain(0); // quiet while paused
    while (aptMainLoop()) {
        hidScanInput();
        u32 down = hidKeysDown();
        if (down & (KEY_B | KEY_START)) break;
        if (down & KEY_DDOWN) sel = (sel + 1) % 5;
        if (down & KEY_DUP) sel = (sel + 4) % 5;
        int pick = (down & KEY_A) ? sel : -1;
        touchPosition t = {};
        if (down & KEY_TOUCH) {
            hidTouchRead(&t);
            if (t.px >= 20 && t.px < 300 && t.py >= 10 && t.py < 230 && (t.py - 10) % 44 < 38) sel = pick = (t.py - 10) / 44;
        }
        if (pick == 0) break;
        if (pick == 1) { musicVol = (musicVol + 1) % 4; applyVolume(); }
        if (pick == 2) { sfxVol = (sfxVol + 1) % 4; applyVolume(); playSfx(SFX_COIN); }
        if (pick == 3) lookSpeed = lookSpeed % 3 + 1;
        if (pick == 4) { quit = true; break; }

        char labels[5][32];
        snprintf(labels[0], 32, "Resume");
        snprintf(labels[1], 32, "Title music: %s", vols[musicVol]);
        snprintf(labels[2], 32, "Sounds: %s", vols[sfxVol]);
        snprintf(labels[3], 32, "Camera: %s", looks[lookSpeed - 1]);
        snprintf(labels[4], 32, "Save & Quit");

        C3D_FrameBegin(C3D_FRAME_SYNCDRAW);
        C2D_TargetClear(top, C2D_Color32(45, 45, 60, 255));
        C2D_SceneBegin(top);
        text("PAUSED", 170, 105);
        C2D_TargetClear(bottom, C2D_Color32(50, 50, 55, 255));
        C2D_SceneBegin(bottom);
        for (int i = 0; i < 5; i++) {
            C2D_DrawRectSolid(20, 10 + i * 44, 0, 280, 38, i == sel ? C2D_Color32(40, 140, 30, 255) : C2D_Color32(95, 95, 100, 255));
            text(labels[i], 34, 20 + i * 44);
        }
        C3D_FrameEnd(0);
    }
    C2D_TextBufDelete(tb);
    saveSettings();
    return quit;
}
// "You Died!" screen. returns true for Save & Quit
static bool runDeath(C3D_RenderTarget *top, C3D_RenderTarget *bottom, const char *cause) {
    C2D_TextBuf tb = C2D_TextBufNew(256);
    auto text = [&](const char *s, float x, float y, float size, u32 color) { // centered
        C2D_Text t;
        C2D_TextBufClear(tb);
        C2D_TextParse(&t, tb, s);
        C2D_DrawText(&t, C2D_WithColor | C2D_AlignCenter, x, y, 0, size, size, color);
    };
    const u32 white = C2D_Color32(255, 255, 255, 255);
    bool quit = false;
    u64 start = osGetTime();
    setRain(0);
    while (aptMainLoop()) {
        hidScanInput();
        u32 down = hidKeysDown();
        bool ready = osGetTime() - start > 1000; // so a jump press doesn't skip this screen
        if (ready) {
            touchPosition t = {};
            if (down & KEY_TOUCH) hidTouchRead(&t);
            bool inside = (down & KEY_TOUCH) && t.px >= 40 && t.px < 280;
            if ((down & KEY_A) || (inside && t.py >= 70 && t.py < 110)) break;
            if (inside && t.py >= 130 && t.py < 170) { quit = true; break; }
        }

        C3D_FrameBegin(C3D_FRAME_SYNCDRAW);
        C2D_TargetClear(top, C2D_Color32(110, 20, 20, 255));
        C2D_SceneBegin(top);
        text("You Died!", 203, 68, 1.4f, C2D_Color32(60, 10, 10, 255)); // shadow
        text("You Died!", 200, 65, 1.4f, white);
        text(cause, 200, 135, 0.6f, white);
        C2D_TargetClear(bottom, C2D_Color32(60, 15, 15, 255));
        C2D_SceneBegin(bottom);
        if (ready) {
            C2D_DrawRectSolid(40, 70, 0, 240, 40, C2D_Color32(95, 95, 100, 255));
            text("Respawn (A)", 160, 81, 0.6f, white);
            C2D_DrawRectSolid(40, 130, 0, 240, 40, C2D_Color32(95, 95, 100, 255));
            text("Save & Quit", 160, 141, 0.6f, white);
        }
        C3D_FrameEnd(0);
    }
    C2D_TextBufDelete(tb);
    return quit;
}
