#pragma once
// Punch Cat add-on: punching or breaking turns you into a boxing cat for a moment. Include after pets.h
#include <png.h>
namespace bw {
#define PUNCH_FILE "sdmc:/3ds/BlockWorld3D/punchcat.on"
#define PUNCH_DIR "sdmc:/3ds/BlockWorld3D/catpunch/" // your own cat_miner.png and cat_miner_back.png (optional)
#define PUNCH_OWN "sdmc:/3ds/BlockWorld3D/punchcat.own" // there once it is bought
static int punchState = -1; // -1 = not checked yet
static float punchTime = 0; // seconds left as a cat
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
const int CATSIZE = 256, CATFRAMES = 64;
// the built-in cat: orange and white, standing up with its paws out
static void paintCat(unsigned char *out, bool back) {
    auto oval = [&](float cx, float cy, float rx, float ry, int r, int g, int b) {
        for (int y = 0; y < 64; y++)
            for (int x = 0; x < 64; x++) {
                float dx = (x + 0.5f - cx) / rx, dy = (y + 0.5f - cy) / ry;
                if (dx * dx + dy * dy > 1) continue;
                for (int j = 0; j < 4; j++)
                    for (int i = 0; i < 4; i++) {
                        unsigned char *p = out + ((y * 4 + j) * CATSIZE + x * 4 + i) * 4;
                        p[0] = r; p[1] = g; p[2] = b; p[3] = 255;
                    }
            }
    };
    const int o[3] = {226, 152, 82}, d[3] = {188, 112, 52};
    if (back) oval(48, 48, 5, 13, d[0], d[1], d[2]);           // tail
    oval(25, 56, 6, 8, o[0], o[1], o[2]); oval(40, 56, 6, 8, o[0], o[1], o[2]); // legs
    oval(22, 62, 6, 3, 250, 236, 220); oval(43, 62, 6, 3, 250, 236, 220);       // feet
    oval(32, 41, 14, 18, o[0], o[1], o[2]);                    // body
    for (int i = 0; i < 4; i++) { oval(20 - i, 13 - i * 2, 5 - i, 3, o[0], o[1], o[2]); oval(44 + i, 13 - i * 2, 5 - i, 3, o[0], o[1], o[2]); } // ears
    oval(32, 20, 15, 13, o[0], o[1], o[2]);                    // head
    oval(13, 36, 8, 5, o[0], o[1], o[2]); oval(52, 31, 8, 5, o[0], o[1], o[2]); // arms, one punching higher
    oval(7, 36, 5, 5, 250, 236, 220); oval(58, 30, 5, 5, 250, 236, 220);        // paws
    if (back) {
        for (int i = 0; i < 3; i++) oval(32, 31 + i * 8, 9, 1.6f, d[0], d[1], d[2]);
        return;
    }
    oval(32, 45, 9, 12, 250, 236, 220);                        // belly
    oval(32, 26, 8, 5, 250, 236, 220);                         // muzzle
    oval(25, 19, 3, 3, 45, 28, 24); oval(39, 19, 3, 3, 45, 28, 24);
    oval(24, 18, 1, 1, 255, 255, 255); oval(38, 18, 1, 1, 255, 255, 255);
    oval(32, 24, 2, 1.5f, 220, 110, 120);
}
// The real animation is read from your own copy of the mod's sheets: 6 across, 22 down, 127 frames.
// Every second frame is kept, shrunk by half, in one 1024 x 1024 texture. Rows are read one at a time to save memory
static bool loadSheet(C3D_Tex *tex, const char *path) {
    FILE *f = fopen(path, "rb");
    if (!f) return false;
    static unsigned char row[1920 * 4];
    png_structp png = png_create_read_struct(PNG_LIBPNG_VER_STRING, nullptr, nullptr, nullptr);
    png_infop info = png ? png_create_info_struct(png) : nullptr;
    volatile bool made = false;
    bool ok = false;
    if (info && !setjmp(png_jmpbuf(png))) {
        png_init_io(png, f);
        png_read_info(png, info);
        if (png_get_image_width(png, info) == 1920 && png_get_image_height(png, info) == 3740 &&
            png_get_bit_depth(png, info) == 8 && png_get_color_type(png, info) == PNG_COLOR_TYPE_RGB_ALPHA &&
            png_get_interlace_type(png, info) == PNG_INTERLACE_NONE && C3D_TexInit(tex, 1024, 1024, GPU_RGBA4)) {
            made = true;
            C3D_TexSetFilter(tex, GPU_LINEAR, GPU_LINEAR);
            u16 *out = (u16 *)tex->data;
            memset(out, 0, 1024 * 1024 * 2);
            for (int y = 0; y < 3740; y++) {
                png_read_row(png, row, nullptr);
                if (y % 170 % 2) continue;
                for (int n = 0; n < CATFRAMES; n++) {
                    const int from = n * 2;
                    if (from / 6 != y / 170) continue;
                    const unsigned char *src = row + (from % 6) * 320 * 4;
                    const int oy = n / 6 * 85 + y % 170 / 2, ox = n % 6 * 160;
                    for (int x = 0; x < 160; x++) {
                        const unsigned char *c = src + x * 8;
                        const int px = ox + x;
                        int m = 0;
                        for (int b = 0; b < 3; b++) m |= ((px >> b) & 1) << (2 * b) | ((oy >> b) & 1) << (2 * b + 1);
                        out[((oy / 8) * 128 + px / 8) * 64 + m] = (c[0] >> 4) << 12 | (c[1] >> 4) << 8 | (c[2] >> 4) << 4 | c[3] >> 4;
                    }
                }
            }
            C3D_TexFlush(tex);
            ok = true;
        }
    }
    if (made && !ok) C3D_TexDelete(tex);
    png_destroy_read_struct(&png, &info, nullptr);
    fclose(f);
    return ok;
}
struct CatFrame { C3D_Tex *tex; Tex3DS_SubTexture part; bool real; };
static C3D_Tex catTex[2];
static int catState[2] = {0, 0}; // 0 not made, 1 drawn cat, 2 real animation, -1 failed
// forgets both pictures, so new sheets are read. call only when the GPU is not using them
static void reloadPunchCat() {
    for (int i = 0; i < 2; i++) {
        if (catState[i] > 0) C3D_TexDelete(&catTex[i]);
        catState[i] = 0;
    }
}
// the picture to show right now. tex is null if nothing could be made
static CatFrame punchCatFrame(bool back) {
    C3D_Tex *tex = catTex;
    int *state = catState;
    if (!state[back]) { // made the first time it is needed
        state[back] = -1;
        if (loadSheet(&tex[back], back ? PUNCH_DIR "cat_miner_back.png" : PUNCH_DIR "cat_miner.png")) state[back] = 2;
        else if (unsigned char *pix = (unsigned char *)calloc(CATSIZE * CATSIZE, 4)) {
            paintCat(pix, back);
            if (petTexture(&tex[back], pix, CATSIZE)) state[back] = 1;
            free(pix);
        }
    }
    if (state[back] == 1) return {&tex[back], {CATSIZE, CATSIZE, 0, 1, 1, 0}, false};
    if (state[back] != 2) return {nullptr, {0, 0, 0, 0, 0, 0}, false};
    const int n = (int)(osGetTime() / 66 % CATFRAMES);
    const float left = n % 6 * 160 / 1024.0f, top = 1 - n / 6 * 85 / 1024.0f;
    return {&tex[back], {160, 85, left, top, left + 160 / 1024.0f, top - 85 / 1024.0f}, true};
}
// a flat cat standing at your feet, always facing the camera. 12 vertices (both sides)
static int punchCatMesh(Vtx *v, const float *feet, float camYaw, const CatFrame &cat) {
    const float tall = 1.8f, half = tall * cat.part.width / cat.part.height / 2, rx = cosf(camYaw) * half, rz = -sinf(camYaw) * half;
    const float low = feet[1], high = low + tall, u0 = cat.part.left, u1 = cat.part.right, v0 = cat.part.bottom, v1 = cat.part.top;
    const Vtx a = {feet[0] - rx, low, feet[2] - rz, u0, v0, 255, 255, 255, 0}, b = {feet[0] + rx, low, feet[2] + rz, u1, v0, 255, 255, 255, 0},
              c = {feet[0] + rx, high, feet[2] + rz, u1, v1, 255, 255, 255, 0}, d = {feet[0] - rx, high, feet[2] - rz, u0, v1, 255, 255, 255, 0};
    const Vtx q[12] = {a, b, c, a, c, d, a, c, b, a, d, c};
    memcpy(v, q, sizeof(q));
    return 12;
}
}
