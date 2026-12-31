#pragma once
// Pause menu: SELECT in a world. Include after sfx.h, citro2d and playerview.h
namespace pm { // main.cpp has its own copies of these names
#include "ui.h"
}

#define SETTINGS_FILE "sdmc:/3ds/BlockWorld3D/settings.bin"
static int lookSpeed = 2; // 1 slow, 2 normal, 3 fast
static int invertY = 0, fovPick = 0, particles = 1, showCoords = 0, gyroOn = 0;
static int viewMode = 0; // 0 first person, 1 third person behind, 2 third person front
static const int fovDegrees[3] = {55, 65, 75};
static char playerName[13] = "You"; // shown above your skin, 12 letters at most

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
        int sky;
        if (fread(&sky, sizeof(sky), 1, f) == 1 && sky >= 0 && sky <= 5) skyLook = sky;
        char name[sizeof(playerName)];
        if (fread(name, sizeof(name), 1, f) == 1 && name[0]) {
            memcpy(playerName, name, sizeof(name));
            playerName[sizeof(playerName) - 1] = 0;
        }
        int shade[2];
        if (fread(shade, sizeof(shade), 1, f) == 1 && shade[1] >= 0 && shade[1] <= 2) { shaderOn = shade[0] != 0; shaderQuality = shade[1]; }
        int gyro;
        if (fread(&gyro, sizeof(gyro), 1, f) == 1) gyroOn = gyro != 0;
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
        fwrite(&skyLook, sizeof(skyLook), 1, f);
        fwrite(playerName, sizeof(playerName), 1, f);
        int shade[2] = {shaderOn, shaderQuality};
        fwrite(shade, sizeof(shade), 1, f);
        fwrite(&gyroOn, sizeof(gyroOn), 1, f);
        fclose(f);
    }
}
// the settings screen, used by the title menu and the pause menu
// like Minecraft: categories on the left, their options on the right
static const char *setCats[6] = {"Profile", "Game", "Video", "Audio", "Help", "Shader"};
static const int setCount[6] = {1, 4, 4, 2, 0, 2};
static void setLeft(const char *s, float x, float y, u32 c) { pm::pixelText(s, x + (strlen(s) * 7 - 2) / 2.0f, y, 1, c); }
static void editName() {
    SwkbdState kb;
    char typed[sizeof(playerName)] = "";
    swkbdInit(&kb, SWKBD_TYPE_NORMAL, 2, sizeof(playerName) - 1);
    swkbdSetHintText(&kb, "Your name");
    swkbdSetInitialText(&kb, playerName);
    swkbdSetValidation(&kb, SWKBD_NOTEMPTY_NOTBLANK, 0, 0);
    if (swkbdInputText(&kb, typed, sizeof(typed)) == SWKBD_BUTTON_RIGHT) strcpy(playerName, typed);
}
static void setChange(int cat, int row, int step) {
    auto turn = [&](int v, int n) { return (v + step + n) % n; };
    if (cat == 0) editName();
    if (cat == 5 && row == 0) shaderOn = !shaderOn;
    if (cat == 5 && row == 1) shaderQuality = turn(shaderQuality, 3);
    if (cat == 1 && row == 0) lookSpeed = turn(lookSpeed - 1, 3) + 1;
    if (cat == 1 && row == 1) invertY = !invertY;
    if (cat == 1 && row == 2) showCoords = !showCoords;
    if (cat == 1 && row == 3) gyroOn = !gyroOn;
    if (cat == 2 && row == 0) fovPick = turn(fovPick, 3);
    if (cat == 2 && row == 1) particles = !particles;
    if (cat == 2 && row == 2) viewMode = turn(viewMode, 3);
    if (cat == 2 && row == 3) { skyLook = turn(skyLook, 6); }
    if (cat == 3 && row == 0) { musicVol = turn(musicVol, 4); applyVolume(); }
    if (cat == 3 && row == 1) { sfxVol = turn(sfxVol, 4); applyVolume(); playSfx(SFX_COIN); }
}
static void drawSettings(int cat, int row) { // the bottom screen
    const u32 white = UI_RGB(255, 255, 255), black = UI_RGB(30, 30, 30), light = UI_RGB(198, 198, 198),
              shade = UI_RGB(130, 130, 130), ink = UI_RGB(55, 55, 55), panel = UI_RGB(49, 50, 51),
              green = UI_RGB(60, 133, 39), grey = UI_RGB(140, 141, 144);
    auto slab = [&](float x, float y, float w, float h, u32 face, u32 low) { // a blocky button
        pm::uiRect(x, y, w, h, black);
        pm::uiRect(x + 2, y + 2, w - 4, h - 4, face);
        pm::uiRect(x + 2, y + h - 5, w - 4, 3, low);
    };
    pm::uiRect(0, 0, 320, 24, light);
    pm::uiRect(0, 22, 320, 2, shade);
    setLeft("< Back", 8, 9, ink);
    pm::pixelText("Settings", 213, 9, 1, ink);
    pm::uiRect(0, 24, 106, 216, panel);
    pm::uiRect(106, 24, 2, 216, black);
    setLeft("General", 6, 28, white);
    static const char *icon[6][11] = { // hand-drawn 11 x 11: o outline, capital = shade
        {"...........", ".o.......o.", ".opo...opo.", ".oppoooppo.", ".owwwwwwwo.", "owwowwwowwo", "owwowwwowwo", "owpwwpwwpwo", ".owwwwwwwo.", "..ooooooo..", "..........."},
        {"...........", "...........", "..ooooooo..", ".oppppppPo.", "oppwpppyppo", "opwwwppppbo", "oppwpppppPo", "opppoooppPo", "oPPo...oPPo", ".oo.....oo.", "..........."},
        {"ooooooooooo", "obbbbbbbbbo", "obbbbbbyybo", "obbbbbbyybo", "obbbgbbbbbo", "obbgggbbbbo", "obgggggbgbo", "oGGGgGGgggo", "ooooooooooo", "....ooo....", "..ooooooo.."},
        {"....ooooooo", "....opppppo", "....oPPPPPo", "....oo...oo", "....oo...oo", "....oo...oo", ".oooo.ooooo", "opppooopppo", "opwpooopwpo", "oPPPo.oPPPo", ".ooo...ooo."},
        {"...........", ".oooo.oooo.", "owwwwowwwwo", "owGGwowGGwo", "owwwwowwwwo", "owGGwowGGwo", "owwwwowwwwo", "owwwwowwwwo", "opppppppppo", ".oooo.oooo.", "..........."},
        {"....ooo....", "...opppo...", ".oo.opo.oo.", "oppooyoopPo", "opppyyypppo", ".ooyywyyoo.", "opppyyypppo", "oPpooyooPPo", ".oo.oPo.oo.", "...oPPPo...", "....ooo...."}};
    for (int i = 0; i < 6; i++) {
        float y = 40 + i * 33;
        slab(4, y, 99, 31, i == cat ? UI_RGB(110, 111, 113) : light, i == cat ? UI_RGB(80, 81, 83) : shade);
        for (int r = 0; r < 11; r++)
            for (int c = 0; c < 11; c++) {
                const char k = icon[i][r][c];
                if (k == '.') continue;
                const u32 col = k == 'o' ? UI_RGB(92, 48, 78) : k == 'w' ? UI_RGB(255, 248, 240) : k == 'p' ? UI_RGB(255, 160, 195)
                              : k == 'P' ? UI_RGB(214, 104, 152) : k == 'y' ? UI_RGB(255, 208, 80) : k == 'b' ? UI_RGB(150, 214, 250)
                              : k == 'g' ? UI_RGB(130, 200, 100) : UI_RGB(170, 140, 165);
                pm::uiRect(9 + c * 2, y + 4 + r * 2, 2, 2, col);
            }
        setLeft(setCats[i], 33, y + 11, i == cat ? white : ink);
    }
    if (cat == 4) {
        const char *help[7][2] = {{"L", "Break / hit"}, {"START", "Use / eat"}, {"SELECT", "Pause"}, {"A / Up", "Jump"},
                                  {"Down", "Crouch"}, {"X / B", "Look up/down"}, {"C-Stick", "Look around"}};
        for (int i = 0; i < 7; i++) {
            setLeft(help[i][0], 116, 36 + i * 28, grey);
            setLeft(help[i][1], 182, 36 + i * 28, white);
        }
        return;
    }
    const char *vols[4] = {"Off", "Low", "Medium", "High"}, *looks[3] = {"Slow", "Normal", "Fast"}, *views[3] = {"First", "Behind", "Front"},
               *skies[6] = {"Day cycle", "Golden", "Pink sunset", "Blue night", "Classic", "Bright day"},
               *quality[3] = {"Low", "Medium", "HD"};
    char fov[8];
    snprintf(fov, sizeof(fov), "%d", fovDegrees[fovPick]);
    const char *label[6][4] = {{"Name (tap to edit)"}, {"Camera Speed", "Invert Look", "Show Coordinates", "Gyro Aim"},
                               {"Field Of View", "Falling Petals", "Camera View", "Sky Look"}, {"Music", "Sounds"}, {}, {"Shaders", "Shader Quality"}};
    const char *value[6][4] = {{playerName}, {looks[lookSpeed - 1]}, {fov, nullptr, views[viewMode], skies[skyLook]}, {vols[musicVol], vols[sfxVol]}, {}, {nullptr, quality[shaderQuality]}};
    const bool on[6][4] = {{false}, {false, invertY != 0, showCoords != 0, gyroOn != 0}, {false, particles != 0}, {false}, {false}, {shaderOn != 0}};
    for (int i = 0; i < setCount[cat]; i++) {
        float y = 28 + i * 52;
        if (i == row) pm::uiRect(110, y, 208, 50, UI_RGB(75, 76, 78));
        setLeft(label[cat][i], 116, y + 7, white);
        if (value[cat][i]) { // a drop down box
            slab(116, y + 20, 196, 26, light, shade);
            if (cat) setLeft("<", 124, y + 29, ink), setLeft(">", 299, y + 29, ink);
            pm::pixelText(value[cat][i], 214, y + 29, 1, ink);
        } else { // a Minecraft switch: the knob slides right when on
            bool o = on[cat][i];
            slab(116, y + 22, 48, 20, o ? green : grey, o ? UI_RGB(40, 95, 28) : UI_RGB(105, 106, 108));
            slab(o ? 142 : 114, y + 20, 24, 24, light, shade);
            setLeft(o ? "On" : "Off", 174, y + 29, grey);
        }
    }
}
static void runSettings(C3D_RenderTarget *top, C3D_RenderTarget *bottom) {
    int cat = 0, row = 0;
    while (aptMainLoop()) {
        hidScanInput();
        u32 down = hidKeysDown();
        if (down & (KEY_B | KEY_START)) break;
        if (down & (KEY_L | KEY_R)) { cat = (cat + ((down & KEY_R) ? 1 : 5)) % 6; row = 0; }
        int n = setCount[cat];
        if (n && (down & KEY_DDOWN)) row = (row + 1) % n;
        if (n && (down & KEY_DUP)) row = (row + n - 1) % n;
        if (n && (down & (KEY_A | KEY_DRIGHT))) setChange(cat, row, 1);
        if (n && (down & KEY_DLEFT)) setChange(cat, row, -1);
        if (down & KEY_TOUCH) {
            touchPosition t;
            hidTouchRead(&t);
            if (t.py < 24 && t.px < 70) break;
            if (t.px < 106 && t.py >= 40 && t.py < 238) { cat = (t.py - 40) / 33; row = 0; }
            else if (t.px >= 110 && t.py >= 28 && t.py < 28 + setCount[cat] * 52) {
                row = (t.py - 28) / 52;
                setChange(cat, row, t.px < 150 ? -1 : 1); // the left arrow goes back
            }
        }

        C3D_FrameBegin(C3D_FRAME_SYNCDRAW);
        C2D_TargetClear(top, UI_RGB(95, 45, 72));
        C2D_SceneBegin(top);
        pm::pixelText("Settings", 200, 70, 3, UI_RGB(255, 244, 222), UI_RGB(255, 178, 204));
        pm::pixelText(setCats[cat], 200, 120, 2, UI_RGB(255, 232, 130));
        pm::pixelText("L / R: category    D-Pad: choose", 200, 170, 1, UI_RGB(255, 244, 222));
        pm::pixelText("A: change    B: back", 200, 186, 1, UI_RGB(255, 244, 222));
        for (int i = 0; i < 2; i++) pm::blossom(100 + i * 190, 78);
        C2D_TargetClear(bottom, UI_RGB(45, 30, 40));
        C2D_SceneBegin(bottom);
        drawSettings(cat, row);
        C3D_FrameEnd(0);
    }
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
        pm::pixelText(playerName, 310, 46, 1, UI_RGB(120, 40, 80));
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
