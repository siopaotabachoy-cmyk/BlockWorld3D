#pragma once
#include <3ds.h>
#include <citro2d.h>
#include <cstdio>
#include <cstring>
#include <dirent.h>
#include <string>
#include <vector>
#include "addon.h"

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
    const int hair[] = {16, 17, 23, 24, 31};                        // fringe and sides
    for (int i : hair) skin[0][i] = 11;
    skin[0][33] = skin[0][38] = 3;                                  // eye whites
    skin[0][34] = skin[0][37] = 2;                                  // eyes
    skin[0][41] = skin[0][46] = 9;                                  // rosy cheeks
    skin[0][51] = skin[0][52] = 11;                                 // smile
}
// Original outfits: face, shirt, pants. Each character is a color number (a = 10)
static const char *outfits[4][3] = {
    {"2222222222222222220000222000000203400430090000900002200000000000",
     "8833338888388388883883888888888888222288882772888888888822222222",
     "1111111111122111111111111121121111111111111111112222222222222222"},
    {"3333333333333333666666666000000603a00a30090000900005500000000000",
     "3330033333500533335555333555555335533553355555533555555335555553",
     "2222222222222222222222222222222222222222222222224444444444444444"},
    {"4444444444444444444444444400004403800830090000900002200000000000",
     "aaaaaaaaaaa33aaaaaaaaaaaaaa77aaaa777777aaa7777aaaa7aa7aa33333333",
     "4444444444433444444444444444444444444444444444443333333333333333"},
    {"2277772222777722555555557777777702400420090000900002200000000000",
     "3383383333833833388888833887788338888883888888888888888888888888",
     "8888888888822888888888888828828888888888888888882222222222222222"},
};
static int outfit = 0; // 0 = default
static void nextOutfit() {
    outfit = (outfit + 1) % 5;
    if (!outfit) { defaultSkin(); return; }
    for (int p = 0; p < 3; p++)
        for (int i = 0; i < 64; i++) {
            char c = outfits[outfit - 1][p][i];
            skin[p][i] = c >= 'a' ? c - 'a' + 10 : c - '0';
        }
}
static void loadSkin() {
    defaultSkin();
    FILE *f = fopen(SKIN_FILE, "rb");
    if (!f) return;
    u8 in[3][64];
    if (fread(in, sizeof(in), 1, f) == 1) {
        bool ok = true;
        for (int i = 0; i < 192; i++) ok = ok && in[i / 64][i % 64] < 12;
        if (ok) memcpy(skin, in, sizeof(skin));
    }
    fclose(f);
}
static void skinRect(float x, float y, float w, float h, int c) {
    C2D_DrawRectSolid(x, y, 0, w, h, C2D_Color32(skinPal[c][0], skinPal[c][1], skinPal[c][2], 255));
}
// k: 100 = normal, lower = darker
static void shadeRect(float x, float y, float w, float h, int c, int k) {
    C2D_DrawRectSolid(x, y, 0, w, h, C2D_Color32(skinPal[c][0] * k / 100, skinPal[c][1] * k / 100,
                                                  skinPal[c][2] * k / 100, 255));
}
// cx = middle of the character, y = top of the head. 88 * s tall
static void drawSkin(float cx, float y, float s) {
    for (int i = 0; i < 64; i++) {
        int col = i % 8, row = i / 8;
        int grain = 100 - (i * 7 + row) % 3 * 4;                     // pixel texture
        shadeRect(cx + (col * 4.5f - 18) * s, y + row * 4.5f * s, 4.5f * s, 4.5f * s, skin[0][i], col == 7 ? grain - 18 : grain);
        shadeRect(cx + (col * 3 - 12) * s, y + (36 + row * 3.25f) * s, 3 * s, 3.25f * s, skin[1][i], col >= 6 ? grain - 15 : grain);
        float leg = col < 4 ? -11 + col * 2.5f : 1 + (col - 4) * 2.5f;
        shadeRect(cx + leg * s, y + (62 + row * 2.75f) * s, 2.5f * s, 2.75f * s, skin[2][i], col >= 4 ? grain - 18 : grain);
    }
    for (int side = 0; side < 2; side++) {
        float ax = cx + (side ? 12 : -19) * s;
        int k = side ? 80 : 92;
        shadeRect(ax, y + 36 * s, 7 * s, 14 * s, skin[1][0], k);    // sleeve
        shadeRect(ax, y + 50 * s, 7 * s, 11 * s, skin[0][49], k);   // arm
        shadeRect(cx + (side ? 1 : -12) * s, y + 82 * s, 11 * s, 6 * s, 2, k); // shoe
    }
}
// Minecraft skin import: takes the front of the head, body and legs
static int nearestColor(const unsigned char *c) {
    int best = 0, bestDist = 1 << 30;
    for (int i = 0; i < 12; i++) {
        int r = c[0] - skinPal[i][0], g = c[1] - skinPal[i][1], b = c[2] - skinPal[i][2];
        int d = 2 * r * r + 4 * g * g + 3 * b * b;
        if (d < bestDist) { bestDist = d; best = i; }
    }
    return best;
}
// converts the next .png in the import folder. returns a message for the screen
static const char *importSkin() {
    static int next = 0;
    const char *folder = "sdmc:/3ds/BlockWorld3D/import";
    std::vector<std::string> found;
    if (DIR *dir = opendir(folder)) {
        while (dirent *e = readdir(dir)) {
            const char *ext = strrchr(e->d_name, '.');
            if (ext && !strcasecmp(ext, ".png")) found.push_back(e->d_name);
        }
        closedir(dir);
    }
    if (found.empty()) return "Put a skin .png in BlockWorld3D/import";
    std::string path = std::string(folder) + "/" + found[next++ % found.size()];
    FILE *f = fopen(path.c_str(), "rb");
    if (!f) return "Could not open the file";
    static unsigned char data[512 * 1024];
    size_t len = fread(data, 1, sizeof(data), f);
    bool whole = fgetc(f) == EOF;
    fclose(f);
    if (!whole) return "That picture is too big";
    int w, h;
    unsigned char *img = readPng(data, len, w, h);
    if (!img) return "Could not read that PNG";
    if (w < 64 || w % 64 || (h != w && h != w / 2)) { free(img); return "Not a Minecraft skin"; }
    int k = w / 64;
    bool tall = h == w; // 64x64 skins have extra layers, 64x32 ones don't
    // the pixel at (x, y) of a 64 wide skin, or the outer layer over it if there is one
    auto pick = [&](int x, int y, int ox, int oy) {
        const unsigned char *c = img + ((size_t)(y * k) * w + x * k) * 4;
        if (ox >= 0) {
            const unsigned char *over = img + ((size_t)(oy * k) * w + ox * k) * 4;
            // old skins can have a solid block where the hat goes, so skip it there
            if (over[3] >= 128 && (tall || over[0] + over[1] + over[2] > 0)) c = over;
        }
        return (u8)nearestColor(c);
    };
    for (int row = 0; row < 8; row++)
        for (int col = 0; col < 8; col++) {
            int i = row * 8 + col, y = row * 12 / 8;
            skin[0][i] = pick(8 + col, 8 + row, 40 + col, 8 + row);
            skin[1][i] = pick(20 + col, 20 + y, tall ? 20 + col : -1, 36 + y);
            if (col < 4) skin[2][i] = pick(4 + col, 20 + y, tall ? 4 + col : -1, 36 + y);
            else if (tall) skin[2][i] = pick(20 + col - 4, 52 + y, 4 + col - 4, 52 + y);
            else skin[2][i] = pick(4 + 7 - col, 20 + y, -1, 0); // mirror the one leg
        }
    free(img);
    return "Imported! Tap SAVE to keep";
}
static void runSkinEditor(C3D_RenderTarget *top, C3D_RenderTarget *bottom) {
    const char *parts[3] = {"Face", "Shirt", "Pants"}, *labels[3] = {"SAVE", "OUTFIT", "BACK"};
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
            if (y < 26 && x >= 196 && x < 312) msg = importSkin();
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
            if (y >= 212 && x >= 108 && x < 212) { nextOutfit(); msg = "Tap SAVE to keep"; }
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
        C2D_DrawRectSolid(196, 4, 0, 116, 22, btn); text("Import PNG", 216, 7);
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
