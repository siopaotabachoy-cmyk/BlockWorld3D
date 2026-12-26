#pragma once
#include <3ds.h>
#include <citro2d.h>
#include <cstdio>
#include <cstring>

#define SKIN_FILE "sdmc:/3ds/BlockWorld3D/skin.bin"
static u8 skin[3][64]; // face, shirt, pants: 8x8 color numbers
static const u8 skinPal[12][3] = {{230,175,135}, {150,100,70}, {95,60,45}, {255,255,255}, {25,25,30}, {220,40,50},
                                  {240,140,40}, {245,215,50}, {80,170,60}, {235,120,160}, {65,60,160}, {150,70,90}};

static void defaultSkin() {
    for (int i = 0; i < 64; i++) {
        skin[0][i] = i < 16 ? 11 : 0;
        skin[1][i] = 9;
        skin[2][i] = 10;
    }
    skin[0][33] = skin[0][34] = skin[0][37] = skin[0][38] = 2; // eyes
}
static void loadSkin() {
    defaultSkin();
    FILE *f = fopen(SKIN_FILE, "rb");
    if (!f) return;
    u8 in[3][64];
    if (fread(in, sizeof(in), 1, f) == 1) {
        bool ok = true;
        for (int i = 0; i < 192; i++) ok = ok && in[0][i] < 12;
        if (ok) memcpy(skin, in, sizeof(skin));
    }
    fclose(f);
}
static void skinRect(float x, float y, float w, float h, int c) {
    C2D_DrawRectSolid(x, y, 0, w, h, C2D_Color32(skinPal[c][0], skinPal[c][1], skinPal[c][2], 255));
}
// cx = middle of the character, y = top of the head
static void drawSkin(float cx, float y, float s) {
    for (int i = 0; i < 64; i++) {
        int col = i % 8, row = i / 8;
        skinRect(cx + (col * 3 - 12) * s, y + row * 3 * s, 3 * s, 3 * s, skin[0][i]);
        skinRect(cx + (col * 3.75f - 15) * s, y + (24 + row * 4) * s, 3.75f * s, 4 * s, skin[1][i]);
        float leg = col < 4 ? -12 + col * 2.75f : 1 + (col - 4) * 2.75f;
        skinRect(cx + leg * s, y + (56 + row * 4) * s, 2.75f * s, 4 * s, skin[2][i]);
    }
    skinRect(cx - 22 * s, y + 24 * s, 7 * s, 30 * s, skin[0][49]); // arms
    skinRect(cx + 15 * s, y + 24 * s, 7 * s, 30 * s, skin[0][49]);
}
static void runSkinEditor(C3D_RenderTarget *top, C3D_RenderTarget *bottom) {
    const char *parts[3] = {"Face", "Shirt", "Pants"}, *labels[3] = {"SAVE", "RESET", "BACK"};
    int part = 0, color = 5;
    const char *msg = "Touch to paint";
    C2D_TextBuf tb = C2D_TextBufNew(256);
    auto text = [&](const char *str, float x, float y) {
        C2D_Text t;
        C2D_TextBufClear(tb);
        C2D_TextParse(&t, tb, str);
        C2D_DrawText(&t, C2D_WithColor, x, y, 0, 0.5f, 0.5f, C2D_Color32(255, 255, 255, 255));
    };
    const u32 btn = C2D_Color32(95, 95, 100, 255);

    while (aptMainLoop()) {
        hidScanInput();
        u32 down = hidKeysDown(), held = hidKeysHeld();
        if (down & (KEY_B | KEY_START)) break;
        touchPosition t = {};
        if (held & KEY_TOUCH) hidTouchRead(&t);
        int x = t.px, y = t.py;
        if ((held & KEY_TOUCH) && x >= 8 && x < 184 && y >= 30 && y < 206) {
            skin[part][(y - 30) / 22 * 8 + (x - 8) / 22] = color;
            msg = "Not saved yet";
        }
        if (down & KEY_R) part = (part + 1) % 3;
        if (down & KEY_L) part = (part + 2) % 3;
        if (down & KEY_TOUCH) {
            if (y < 26 && x < 40) part = (part + 2) % 3;
            if (y < 26 && x >= 150 && x < 190) part = (part + 1) % 3;
            if (x >= 196 && x < 312 && y >= 30 && y < 204) color = (y - 30) / 29 * 2 + (x - 196) / 58;
            if (y >= 212 && x < 104) {
                FILE *f = fopen(SKIN_FILE, "wb");
                msg = "Could not save";
                if (f) {
                    if (fwrite(skin, sizeof(skin), 1, f) == 1) msg = "Saved!";
                    fclose(f);
                }
            }
            if (y >= 212 && x >= 108 && x < 212) { defaultSkin(); msg = "Reset. Tap SAVE to keep"; }
            if (y >= 212 && x >= 216) break;
        }

        C3D_FrameBegin(C3D_FRAME_SYNCDRAW);
        C2D_TargetClear(top, C2D_Color32(45, 45, 60, 255));
        C2D_SceneBegin(top);
        text("DRESSING ROOM", 12, 10);
        text(msg, 12, 214);
        drawSkin(200, 30, 2);

        C2D_TargetClear(bottom, C2D_Color32(50, 50, 55, 255));
        C2D_SceneBegin(bottom);
        C2D_DrawRectSolid(8, 4, 0, 30, 22, btn); text("<", 18, 7);
        text(parts[part], 70, 7);
        C2D_DrawRectSolid(154, 4, 0, 30, 22, btn); text(">", 164, 7);
        for (int i = 0; i < 64; i++) skinRect(8 + (i % 8) * 22, 30 + (i / 8) * 22, 21, 21, skin[part][i]);
        for (int i = 0; i < 12; i++) {
            float px = 196 + (i % 2) * 58, py = 30 + (i / 2) * 29;
            if (i == color) C2D_DrawRectSolid(px - 2, py - 2, 0, 57, 29, C2D_Color32(255, 255, 255, 255));
            skinRect(px, py, 53, 25, i);
        }
        for (int i = 0; i < 3; i++) { C2D_DrawRectSolid(4 + i * 106, 212, 0, 100, 26, btn); text(labels[i], 34 + i * 106, 217); }
        C3D_FrameEnd(0);
    }
    C2D_TextBufDelete(tb);
    loadSkin(); // drop unsaved changes
}
