#pragma once
// Pause menu: SELECT in a world. Include after sfx.h, citro2d and playerview.h
namespace pm { // main.cpp has its own copies of these names
#include "ui.h"
}

#define SETTINGS_FILE "sdmc:/3ds/BlockWorld3D/settings.bin"
static int lookSpeed = 2; // 1 slow, 2 normal, 3 fast
static int invertY = 0, fovPick = 0, particles = 1, showCoords = 0;
static int viewMode = 0; // 0 first person, 1 third person behind, 2 third person front
static const int fovDegrees[3] = {55, 65, 75};

static void loadSettings() {
    int in[3];
    if (FILE *f = fopen(SETTINGS_FILE, "rb")) {
        if (fread(in, sizeof(in), 1, f) == 1 && in[0] >= 0 && in[0] <= 3 && in[1] >= 0 && in[1] <= 3 && in[2] >= 1 && in[2] <= 3) {
            musicVol = in[0]; sfxVol = in[1]; lookSpeed = in[2];
        }
        int more[4]; // newer settings: older files simply don't have them
        if (fread(more, sizeof(more), 1, f) == 1 && more[1] >= 0 && more[1] <= 2) {
            invertY = more[0] != 0; fovPick = more[1]; particles = more[2] != 0; showCoords = more[3] != 0;
        }
        fclose(f);
    }
    applyVolume();
}
static void saveSettings() {
    int out[3] = {musicVol, sfxVol, lookSpeed};
    if (FILE *f = fopen(SETTINGS_FILE, "wb")) {
        fwrite(out, sizeof(out), 1, f);
        int more[4] = {invertY, fovPick, particles, showCoords};
        fwrite(more, sizeof(more), 1, f);
        fclose(f);
    }
}
// the settings screen, used by the title menu and the pause menu
static void runSettings(C3D_RenderTarget *top, C3D_RenderTarget *bottom) {
    C2D_TextBuf tb = C2D_TextBufNew(256);
    auto text = [&](const char *s, float x, float y) {
        C2D_Text t;
        C2D_TextBufClear(tb);
        C2D_TextParse(&t, tb, s);
        C2D_DrawText(&t, C2D_WithColor, x, y, 0, 0.5f, 0.5f, C2D_Color32(255, 255, 255, 255));
    };
    const char *vols[4] = {"Off", "Low", "Medium", "High"}, *looks[3] = {"Slow", "Normal", "Fast"}, *onOff[2] = {"OFF", "ON"};
    const int ROWS = 8;
    int sel = 0;
    while (aptMainLoop()) {
        hidScanInput();
        u32 down = hidKeysDown();
        if (down & (KEY_B | KEY_START)) break;
        if (down & KEY_DDOWN) sel = (sel + 1) % ROWS;
        if (down & KEY_DUP) sel = (sel + ROWS - 1) % ROWS;
        int pick = (down & KEY_A) ? sel : -1;
        if (down & KEY_TOUCH) {
            touchPosition t;
            hidTouchRead(&t);
            if (t.px >= 20 && t.px < 300 && t.py >= 4 && t.py < 4 + ROWS * 29) sel = pick = (t.py - 4) / 29;
        }
        if (pick == 0) { musicVol = (musicVol + 1) % 4; applyVolume(); }
        if (pick == 1) { sfxVol = (sfxVol + 1) % 4; applyVolume(); playSfx(SFX_COIN); }
        if (pick == 2) lookSpeed = lookSpeed % 3 + 1;
        if (pick == 3) invertY = !invertY;
        if (pick == 4) fovPick = (fovPick + 1) % 3;
        if (pick == 5) particles = !particles;
        if (pick == 6) showCoords = !showCoords;
        if (pick == 7) break;

        char labels[ROWS][32];
        snprintf(labels[0], 32, "Music: %s", vols[musicVol]);
        snprintf(labels[1], 32, "Sounds: %s", vols[sfxVol]);
        snprintf(labels[2], 32, "Camera speed: %s", looks[lookSpeed - 1]);
        snprintf(labels[3], 32, "Invert look up/down: %s", onOff[invertY]);
        snprintf(labels[4], 32, "Field of view: %d", fovDegrees[fovPick]);
        snprintf(labels[5], 32, "Falling petals: %s", onOff[particles]);
        snprintf(labels[6], 32, "Show coordinates: %s", onOff[showCoords]);
        snprintf(labels[7], 32, "Done");

        C3D_FrameBegin(C3D_FRAME_SYNCDRAW);
        C2D_TargetClear(top, C2D_Color32(45, 45, 60, 255));
        C2D_SceneBegin(top);
        text("SETTINGS", 164, 105);
        C2D_TargetClear(bottom, C2D_Color32(50, 50, 55, 255));
        C2D_SceneBegin(bottom);
        for (int i = 0; i < ROWS; i++) {
            C2D_DrawRectSolid(20, 4 + i * 29, 0, 280, 26, i == sel ? C2D_Color32(40, 140, 30, 255) : C2D_Color32(95, 95, 100, 255));
            text(labels[i], 34, 9 + i * 29);
        }
        C3D_FrameEnd(0);
    }
    C2D_TextBufDelete(tb);
    saveSettings();
}
// set by main.cpp
typedef void (*PauseScreen)(C3D_RenderTarget *, C3D_RenderTarget *);
static PauseScreen pauseAddons = nullptr, pauseDressing = nullptr;

static void mcButton(float x, float y, float w, float h, const char *label, bool on) {
    pm::uiRect(x, y, w, h, on ? UI_RGB(255, 255, 255) : UI_RGB(30, 30, 30));
    pm::uiRect(x + 2, y + 2, w - 4, h - 4, on ? UI_RGB(40, 130, 30) : UI_RGB(198, 198, 198));
    pm::uiRect(x + 2, y + h - 5, w - 4, 3, on ? UI_RGB(28, 92, 22) : UI_RGB(130, 130, 130));
    pm::pixelText(label, x + w / 2, floorf(y + h / 2 - 5), 1, on ? UI_RGB(255, 255, 255) : UI_RGB(50, 50, 50));
}
// a cherry branch growing in from a top corner, side = 1 left, -1 right (w = screen width)
static void sakuraBranch(float w, int side) {
    auto X = [&](float x, float wide) { return side > 0 ? x : w - x - wide; };
    for (int i = 0; i < 10; i++) pm::uiRect(X(i * 6, 7), 2 + i * 2, 7, i < 5 ? 5 : 3, UI_RGB(110, 70, 60));
    const int at[7][2] = {{2,8}, {16,0}, {26,16}, {40,6}, {50,24}, {58,14}, {4,28}};
    for (auto &b : at) pm::blossom(X(b[0], 10), b[1]);
}
static void sakuraPetals(float w, float sec) {
    for (int i = 0; i < 18; i++) {
        float x = fmodf(i * 97 + sec * (14 + i % 4 * 5), w), y = fmodf(i * 53 + sec * (22 + i % 3 * 9), 240);
        x += sinf(sec * 2 + i) * 6;
        pm::uiRect(x, y, 4, 3, UI_RGB(255, 190, 215));
        pm::uiRect(x + 2, y + 2, 3, 2, UI_RGB(240, 140, 180));
    }
}
// returns true for Save & Quit
static bool runPause(C3D_RenderTarget *top, C3D_RenderTarget *bottom) {
    bool quit = false;
    int sel = 0;
    bool help = false;
    const char *labels[6] = {"Resume Game", "Browse Add-ons!", "Save & Quit", "Set", "Help", "Cam"};
    // x, y, w, h of the six buttons, on each screen
    const int big[6][4] = {{48,62,140,23}, {48,88,140,23}, {48,114,140,23}, {68,142,32,20}, {102,142,32,20}, {136,142,32,20}};
    const int low[6][4] = {{40,14,240,34}, {40,54,240,34}, {40,94,240,34}, {40,138,74,30}, {123,138,74,30}, {206,138,74,30}};
    setRain(0); // quiet while paused
    while (aptMainLoop()) {
        hidScanInput();
        u32 down = hidKeysDown();
        if (down & (KEY_B | KEY_SELECT | KEY_START)) break;
        if (down & (KEY_DDOWN | KEY_DRIGHT)) sel = (sel + 1) % 6;
        if (down & (KEY_DUP | KEY_DLEFT)) sel = (sel + 5) % 6;
        int pick = (down & KEY_A) ? sel : -1;
        bool dress = down & KEY_X;
        if (down & KEY_Y) pick = 5;
        if (down & KEY_TOUCH) {
            touchPosition t;
            hidTouchRead(&t);
            for (int i = 0; i < 6; i++)
                if (t.px >= low[i][0] && t.px < low[i][0] + low[i][2] && t.py >= low[i][1] && t.py < low[i][1] + low[i][3]) sel = pick = i;
            if (t.px >= 80 && t.px < 240 && t.py >= 190 && t.py < 222) dress = true;
        }
        if (pick == 0) break;
        if (pick == 1 && pauseAddons) { pauseAddons(top, bottom); continue; }
        if (pick == 2) { quit = true; break; }
        if (pick == 3) { runSettings(top, bottom); continue; }
        if (pick == 4) help = !help;
        if (pick == 5) viewMode = (viewMode + 1) % 3;
        if (dress && pauseDressing) { pauseDressing(top, bottom); continue; }

        C3D_FrameBegin(C3D_FRAME_SYNCDRAW);
        C2D_TargetClear(top, UI_RGB(255, 214, 230));
        C2D_SceneBegin(top);
        pm::uiRect(0, 170, 400, 70, UI_RGB(150, 205, 130));            // ground
        C2D_DrawRectSolid(0, 0, 0, 222, 240, C2D_Color32(90, 30, 60, 165)); // dark side panel
        pm::pixelText("BlockWorld3D", 119, 27, 2, UI_RGB(40, 40, 40));
        pm::pixelText("BlockWorld3D", 118, 25, 2, UI_RGB(255, 182, 210));
        for (int i = 0; i < 6; i++) mcButton(big[i][0], big[i][1], big[i][2], big[i][3], labels[i], i == sel);
        pm::uiRect(68, 167, 100, 16, UI_RGB(20, 80, 15));
        pm::pixelText("Game is paused", 118, 172, 1, UI_RGB(255, 255, 255));
        pm::uiRect(292, 176, 64, 40, UI_RGB(240, 150, 188)); // the block you stand on
        pm::pixelText("You", 310, 46, 1, UI_RGB(120, 40, 80));
        for (int r = 0; r < 32; r++) // your skin, with a darker side for depth
            for (int c = 0; c < 16; c++) {
                const u8 *p = bw::playerSkin[r][c];
                if (!p[3]) continue;
                pm::uiRect(282 + c * 4, 60 + r * 4, 4, 4, UI_RGB(p[0] * 6 / 10, p[1] * 6 / 10, p[2] * 6 / 10));
                pm::uiRect(278 + c * 4, 60 + r * 4, 4, 4, UI_RGB(p[0], p[1], p[2]));
            }
        mcButton(242, 202, 132, 22, "(X) Dressing Room", false);

        float sec = particles ? (osGetTime() % 600000) / 1000.0f : 0;
        sakuraBranch(400, 1);
        sakuraBranch(400, -1);
        for (int i = 0; i < 3; i++) { pm::blossom(44, 70 + i * 26); pm::blossom(182, 70 + i * 26); }
        if (particles) sakuraPetals(400, sec);

        C2D_TargetClear(bottom, UI_RGB(95, 45, 72));
        C2D_SceneBegin(bottom);
        for (int i = 0; i < 6; i++) mcButton(low[i][0], low[i][1], low[i][2], low[i][3], labels[i], i == sel);
        if (help) {
            pm::pixelText("SELECT: pause   START: use / eat", 160, 176, 1, UI_RGB(255, 255, 255));
        }
        mcButton(80, 190, 160, 32, "(X) Dressing Room", false);
        for (int i = 0; i < 3; i++) { pm::blossom(35, 26 + i * 40); pm::blossom(275, 26 + i * 40); }
        if (particles) sakuraPetals(320, sec + 40);
        C3D_FrameEnd(0);
    }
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
