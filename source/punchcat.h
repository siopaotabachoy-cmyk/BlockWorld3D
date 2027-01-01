#pragma once
// Punch Cat add-on: punching or breaking turns you into a boxing cat for a moment. Include after pets.h
#include <png.h>
#include "minelog.h"
namespace bw {
#define PUNCH_FILE "sdmc:/3ds/BlockWorld3D/punchcat.on"
#define PUNCH_DIR "sdmc:/3ds/BlockWorld3D/catpunch/" // your own copy of the Cat Miner pack or its two sheets
#define PUNCH_OWN "sdmc:/3ds/BlockWorld3D/punchcat.own" // there once it is bought
static int punchState = -1; // -1 = not checked yet
static float punchTime = 0; // seconds left as a cat
static u64 punchStart = 0;   // when this turn as a cat began, so the animation starts at frame 0
static bool punchCatOn() {
    if (punchState < 0) {
        FILE *f = fopen(PUNCH_FILE, "rb");
        punchState = f != nullptr;
        if (f) fclose(f);
    }
    return punchState == 1;
}
static bool setPunchCat(bool on) {
    if (on) {
        FILE *f = fopen(PUNCH_FILE, "wb");
        if (!f) return false;
        fclose(f);
    } else remove(PUNCH_FILE);
    punchState = on;
    return true;
}
static bool setPunchOwned(bool owned) {
    if (!owned) return !remove(PUNCH_OWN);
    FILE *f = fopen(PUNCH_OWN, "wb");
    if (!f) return false;
    fclose(f);
    return true;
}
static bool punchCatOwned() {
    if (FILE *f = fopen(PUNCH_OWN, "rb")) { fclose(f); return true; }
    if (!punchCatOn()) return false;
    setPunchOwned(true); // turned on back when it was free: keep it
    return true;
}
// same as the pack: 127 frames at 30 per second, 6 across on each sheet
const int CATFRAMES = 127, CATFPS = 30;
const int CATPAGE = 72; // frames that fit in one 1024 x 1024 texture
// Read from your own copy of the sheets, never built into the game. All 127 frames are kept, at half size,
// in two 1024 x 1024 textures. Rows are read one at a time to save memory
static bool loadSheet(C3D_Tex *tex, const char *path) {
    FILE *f = fopen(path, "rb");
    if (!f) return false;
    static unsigned char row[1920 * 4];
    png_structp png = png_create_read_struct(PNG_LIBPNG_VER_STRING, nullptr, nullptr, nullptr);
    png_infop info = png ? png_create_info_struct(png) : nullptr;
    volatile int made = 0;
    bool ok = false;
    if (info && !setjmp(png_jmpbuf(png))) {
        png_init_io(png, f);
        png_read_info(png, info);
        if (png_get_image_width(png, info) == 1920 && png_get_image_height(png, info) == 3740 &&
            png_get_bit_depth(png, info) == 8 && png_get_color_type(png, info) == PNG_COLOR_TYPE_RGB_ALPHA &&
            png_get_interlace_type(png, info) == PNG_INTERLACE_NONE) {
            while (made < 2 && C3D_TexInit(&tex[made], 1024, 1024, GPU_RGBA4)) {
                C3D_TexSetFilter(&tex[made], GPU_LINEAR, GPU_LINEAR);
                memset(tex[made].data, 0, 1024 * 1024 * 2);
                made = made + 1;
            }
        }
        if (made == 2) {
            for (int y = 0; y < 3740; y++) {
                png_read_row(png, row, nullptr);
                if (y % 170 % 2) continue;
                for (int col = 0; col < 6; col++) {
                    const int n = y / 170 * 6 + col;
                    if (n >= CATFRAMES) break;
                    u16 *out = (u16 *)tex[n / CATPAGE].data;
                    const unsigned char *src = row + col * 320 * 4;
                    const int k = n % CATPAGE, oy = k / 6 * 85 + y % 170 / 2, ox = col * 160;
                    for (int x = 0; x < 160; x++) {
                        const unsigned char *c = src + x * 8;
                        const int px = ox + x;
                        int m = 0;
                        for (int b = 0; b < 3; b++) m |= ((px >> b) & 1) << (2 * b) | ((oy >> b) & 1) << (2 * b + 1);
                        out[((oy / 8) * 128 + px / 8) * 64 + m] = (c[0] >> 4) << 12 | (c[1] >> 4) << 8 | (c[2] >> 4) << 4 | c[3] >> 4;
                    }
                }
            }
            C3D_TexFlush(&tex[0]);
            C3D_TexFlush(&tex[1]);
            ok = true;
        }
    }
    if (!ok)
        for (int i = 0; i < made; i++) C3D_TexDelete(&tex[i]);
    png_destroy_read_struct(&png, &info, nullptr);
    fclose(f);
    return ok;
}
struct CatFrame { C3D_Tex *tex; Tex3DS_SubTexture part; bool real; };
static C3D_Tex catTex[2][2];      // front and back, two textures each
static int catState[2] = {0, 0}; // 0 not tried, 1 loaded, -1 no sheet
// forgets both animations, so new sheets are read. call only when the GPU is not using them
static void reloadPunchCat() {
    for (int i = 0; i < 2; i++) {
        if (catState[i] > 0) { C3D_TexDelete(&catTex[i][0]); C3D_TexDelete(&catTex[i][1]); }
        catState[i] = 0;
    }
}
// the picture to show right now. tex is null without the sheets, then you stay yourself
static CatFrame punchCatFrame(bool back) {
    if (!catState[back]) { // loaded the first time it is needed
        mineLog("P1 loading Punch Cat picture");
        catState[back] = loadSheet(catTex[back], back ? PUNCH_DIR "cat_miner_back.png" : PUNCH_DIR "cat_miner.png") ? 1 : -1;
        mineLog(catState[back] == 1 ? "P2 Punch Cat loaded" : "P2 no Punch Cat picture");
    }
    if (catState[back] != 1) return {nullptr, {0, 0, 0, 0, 0, 0}, false};
    const int n = (int)((osGetTime() - punchStart) * CATFPS / 1000 % CATFRAMES), k = n % CATPAGE;
    const float left = k % 6 * 160 / 1024.0f, top = 1 - k / 6 * 85 / 1024.0f;
    return {&catTex[back][n / CATPAGE], {160, 85, left, top, left + 160 / 1024.0f, top - 85 / 1024.0f}, true};
}
// a flat cat standing at your feet, always facing the camera. 12 vertices (both sides)
static int punchCatMesh(Vtx *v, const float *feet, float camYaw, const CatFrame &cat) {
    const float tall = 2.23f, half = tall * cat.part.width / cat.part.height / 2, rx = cosf(camYaw) * half, rz = -sinf(camYaw) * half;
    const float low = feet[1], high = low + tall, u0 = cat.part.left, u1 = cat.part.right, v0 = cat.part.bottom, v1 = cat.part.top;
    const Vtx a = {feet[0] - rx, low, feet[2] - rz, u0, v0, 255, 255, 255, 0}, b = {feet[0] + rx, low, feet[2] + rz, u1, v0, 255, 255, 255, 0},
              c = {feet[0] + rx, high, feet[2] + rz, u1, v1, 255, 255, 255, 0}, d = {feet[0] - rx, high, feet[2] - rz, u0, v1, 255, 255, 255, 0};
    const Vtx q[12] = {a, b, c, a, c, d, a, c, b, a, d, c};
    memcpy(v, q, sizeof(q));
    return 12;
}
}
