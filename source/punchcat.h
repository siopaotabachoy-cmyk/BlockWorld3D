#pragma once
// Punch Cat add-on: punching or breaking turns you into a boxing cat for a moment. Include after pets.h
#include "addon.h"
namespace bw {
#define PUNCH_FILE "sdmc:/3ds/BlockWorld3D/punchcat.on"
#define PUNCH_DIR "sdmc:/3ds/BlockWorld3D/catpunch/" // your own cat_miner.png and cat_miner_back.png (optional)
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
const int CATSIZE = 256;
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
// loads your own picture if it is on the SD card, trimmed to the cat and standing on the bottom edge
static bool customCat(unsigned char *out, const char *path) {
    FILE *f = fopen(path, "rb");
    if (!f) return false;
    fseek(f, 0, SEEK_END);
    long len = ftell(f);
    fseek(f, 0, SEEK_SET);
    unsigned char *data = len > 0 && len <= 3 * 1024 * 1024 ? (unsigned char *)malloc(len) : nullptr;
    bool read = data && fread(data, 1, len, f) == (size_t)len;
    fclose(f);
    int w = 0, h = 0;
    unsigned char *img = read ? readPng(data, len, w, h) : nullptr;
    free(data);
    if (!img) return false;
    int x0 = w, y0 = h, x1 = -1, y1 = -1;
    for (int y = 0; y < h; y++)
        for (int x = 0; x < w; x++)
            if (img[((size_t)y * w + x) * 4 + 3] > 127) {
                if (x < x0) x0 = x;
                if (x > x1) x1 = x;
                if (y < y0) y0 = y;
                if (y > y1) y1 = y;
            }
    if (x1 >= 0) {
        int bw_ = x1 - x0 + 1, bh = y1 - y0 + 1, big = bw_ > bh ? bw_ : bh;
        int nw = bw_ * CATSIZE / big, nh = bh * CATSIZE / big, left = (CATSIZE - nw) / 2, top = CATSIZE - nh;
        memset(out, 0, CATSIZE * CATSIZE * 4);
        for (int y = 0; y < nh; y++)
            for (int x = 0; x < nw; x++)
                memcpy(out + ((top + y) * CATSIZE + left + x) * 4, img + ((size_t)(y0 + y * bh / nh) * w + x0 + x * bw_ / nw) * 4, 4);
    }
    free(img);
    return x1 >= 0;
}
static C3D_Tex *punchCatTex(bool back) { // made the first time it is needed
    static C3D_Tex tex[2];
    static int state[2] = {0, 0}; // 0 not made, 1 ready, -1 failed
    if (!state[back]) {
        unsigned char *pix = (unsigned char *)calloc(CATSIZE * CATSIZE, 4);
        state[back] = -1;
        if (pix) {
            if (!customCat(pix, back ? PUNCH_DIR "cat_miner_back.png" : PUNCH_DIR "cat_miner.png")) paintCat(pix, back);
            if (petTexture(&tex[back], pix, CATSIZE)) state[back] = 1;
            free(pix);
        }
    }
    return state[back] == 1 ? &tex[back] : nullptr;
}
// a flat cat standing at your feet, always facing the camera. 12 vertices (both sides)
static int punchCatMesh(Vtx *v, const float *feet, float camYaw, float punch) {
    const float half = 0.9f, rx = cosf(camYaw) * half, rz = -sinf(camYaw) * half;
    const float low = feet[1] + 0.08f * fabsf(sinf(punch * 14)), high = low + half * 2; // a little bounce
    const Vtx a = {feet[0] - rx, low, feet[2] - rz, 0, 0, 255, 255, 255, 0}, b = {feet[0] + rx, low, feet[2] + rz, 1, 0, 255, 255, 255, 0},
              c = {feet[0] + rx, high, feet[2] + rz, 1, 1, 255, 255, 255, 0}, d = {feet[0] - rx, high, feet[2] - rz, 0, 1, 255, 255, 255, 0};
    const Vtx q[12] = {a, b, c, a, c, d, a, c, b, a, d, c};
    memcpy(v, q, sizeof(q));
    return 12;
}
}
