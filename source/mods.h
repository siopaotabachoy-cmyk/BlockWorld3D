#pragma once
#include <3ds.h>
#include <citro2d.h>
#include <cstdio>
#include "download.h"

// Mod maker: paint a 16x16 block texture and save it to the mods folder
static void runModMaker(C3D_RenderTarget *top, C3D_RenderTarget *bottom) {
    const char *names[8] = {"Grass top", "Grass side", "Dirt", "Stone", "Wood", "Leaves", "Planks", "Sand"};
    const int tiles[8] = {0, 1, 2, 3, 4, 5, 7, 8};
    const u8 pal[12][3] = {{0,0,0}, {255,255,255}, {130,130,135}, {220,40,50}, {245,140,40}, {245,215,50},
                           {105,180,60}, {45,105,35}, {60,130,230}, {150,80,190}, {135,95,60}, {218,204,150}};
    const int base[8] = {6, 10, 10, 2, 10, 7, 11, 11};
    u8 pix[768];
    int block = 0, color = 3;
    bool load = true;
    const char *msg = "Touch to paint";
    char path[64];
    C2D_TextBuf tb = C2D_TextBufNew(256);
    auto rect = [](float x, float y, float w, float h, const u8 *c) {
        C2D_DrawRectSolid(x, y, 0, w, h, C2D_Color32(c[0], c[1], c[2], 255));
    };
    auto text = [&](const char *s, float x, float y) {
        C2D_Text t;
        C2D_TextBufClear(tb);
        C2D_TextParse(&t, tb, s);
        C2D_DrawText(&t, C2D_WithColor, x, y, 0, 0.5f, 0.5f, C2D_Color32(255, 255, 255, 255));
    };
    const u8 btn[3] = {95, 95, 100}, white[3] = {255, 255, 255};

    while (aptMainLoop()) {
        snprintf(path, sizeof(path), "sdmc:/3ds/BlockWorld3D/mods/block%d.bin", tiles[block]);
        if (load) { // saved mod, or a plain starting color
            FILE *f = fopen(path, "rb");
            if (!f || fread(pix, sizeof(pix), 1, f) != 1)
                for (int i = 0; i < 768; i++) pix[i] = pal[base[block]][i % 3];
            if (f) fclose(f);
            load = false;
        }
        hidScanInput();
        u32 down = hidKeysDown(), held = hidKeysHeld();
        if (down & (KEY_B | KEY_START)) break;
        touchPosition t = {};
        if (held & KEY_TOUCH) hidTouchRead(&t);
        int x = t.px, y = t.py;
        if ((held & KEY_TOUCH) && x >= 8 && x < 184 && y >= 30 && y < 206) {
            int i = (y - 30) / 11 * 16 + (x - 8) / 11;
            for (int k = 0; k < 3; k++) pix[i * 3 + k] = pal[color][k];
            msg = "Not saved yet";
        }
        int step = (down & KEY_R) ? 1 : (down & KEY_L) ? 7 : 0;
        if (down & KEY_TOUCH) {
            if (y < 26 && x >= 256 && x < 312) { msg = importAddon(); load = true; continue; }
            if (y < 26 && x >= 196 && x < 252) { msg = downloadAddon(top); load = true; continue; }
            if (y < 26 && x < 40) step = 7;
            if (y < 26 && x >= 150 && x < 190) step = 1;
            if (x >= 196 && x < 312 && y >= 30 && y < 204) color = (y - 30) / 29 * 2 + (x - 196) / 58;
            if (y >= 212 && x < 104) {
                FILE *f = fopen(path, "wb");
                msg = "Could not save";
                if (f) {
                    if (fwrite(pix, sizeof(pix), 1, f) == 1) msg = "Saved! Open a world";
                    fclose(f);
                }
            }
            if (y >= 212 && x >= 108 && x < 212) { remove(path); load = true; msg = "Mod removed"; }
            if (y >= 212 && x >= 216) break;
        }

        C3D_FrameBegin(C3D_FRAME_SYNCDRAW);
        C2D_TargetClear(top, C2D_Color32(45, 45, 60, 255));
        C2D_SceneBegin(top);
        text("MOD MAKER - preview", 12, 10);
        text(msg, 12, 214);
        for (int n = 0; n < 6; n++) // how it looks side by side
            for (int i = 0; i < 256; i++)
                rect(104 + (n % 3) * 64 + (i % 16) * 4, 48 + (n / 3) * 64 + (i / 16) * 4, 4, 4, pix + i * 3);

        C2D_TargetClear(bottom, C2D_Color32(50, 50, 55, 255));
        C2D_SceneBegin(bottom);
        rect(8, 4, 30, 22, btn); text("<", 18, 7);
        text(names[block], 58, 7);
        rect(154, 4, 30, 22, btn); text(">", 164, 7);
        rect(196, 4, 56, 22, btn); text("URL", 210, 7);
        rect(256, 4, 56, 22, btn); text("SD", 274, 7);
        for (int i = 0; i < 256; i++) rect(8 + (i % 16) * 11, 30 + (i / 16) * 11, 10, 10, pix + i * 3);
        for (int i = 0; i < 12; i++) {
            float px = 196 + (i % 2) * 58, py = 30 + (i / 2) * 29;
            if (i == color) rect(px - 2, py - 2, 57, 29, white);
            rect(px, py, 53, 25, pal[i]);
        }
        const char *labels[3] = {"SAVE", "REMOVE", "BACK"};
        for (int i = 0; i < 3; i++) { rect(4 + i * 106, 212, 100, 26, btn); text(labels[i], 30 + i * 106, 217); }
        C3D_FrameEnd(0);
        if (step) { block = (block + step) % 8; load = true; msg = "Touch to paint"; }
    }
    C2D_TextBufDelete(tb);
}
