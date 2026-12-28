#include <3ds.h>
#include <citro2d.h>
#include <sys/stat.h>
#include <cstdio>
#include <cstring>
#include <ctime>
#include <cmath>
#include <cstdlib>
#include <algorithm>
#include "world.h"
#include "mods.h"
#include "skin.h"
#include "skinpack.h"
#include "mythskins.h"
#include "aethericon.h"
#include "shaderphotos.h"
#include "music.h"
#include "playcoins.h"

#define GAME_DIR "sdmc:/3ds/BlockWorld3D"
#define MAXW 32
#define RGB(r, g, b) C2D_Color32(r, g, b, 255)

struct World { char name[25]; char date[12]; int mode; unsigned seed; int diff; int noMods; int shader; }; // shader: 0 = Market choice, 1 = off, 2+ = pack
static World worlds[MAXW];
static int count = 0;
static C2D_TextBuf buf;

static void save() {
    FILE *f = fopen(GAME_DIR "/worlds.txt", "w");
    if (!f) return;
    for (int i = 0; i < count; i++)
        fprintf(f, "%d|%s|%u|%s\n", worlds[i].mode + (worlds[i].diff + 1) * 10 + worlds[i].noMods * 100 + worlds[i].shader * 1000, worlds[i].date, worlds[i].seed, worlds[i].name);
    fclose(f);
}
static void load() {
    FILE *f = fopen(GAME_DIR "/worlds.txt", "r");
    if (!f) return;
    char line[96];
    while (count < MAXW && fgets(line, sizeof(line), f)) {
        World &w = worlds[count];
        if (sscanf(line, "%d|%11[^|]|%u|%24[^\n]", &w.mode, w.date, &w.seed, w.name) == 4) {
            w.shader = w.mode / 1000;
            if (w.shader < 0 || w.shader > SHADERS + 1) w.shader = 0;
            w.noMods = (w.mode / 100) % 10 ? 1 : 0;
            w.mode %= 100;
            w.diff = w.mode >= 10 ? w.mode / 10 - 1 : 2; // old saves = Normal
            if (w.diff < 0 || w.diff > 3) w.diff = 2;
            w.mode %= 10;
            count++;
        }
    }
    fclose(f);
}

static void text(const char *s, float x, float y, float size, u32 color, bool center = false) {
    C2D_Text t;
    C2D_TextBufClear(buf);
    C2D_TextParse(&t, buf, s);
    C2D_TextOptimize(&t);
    C2D_DrawText(&t, C2D_WithColor | (center ? C2D_AlignCenter : C2D_AlignLeft), x, y, 0, size, size, color);
}
static void rect(float x, float y, float w, float h, u32 c) { C2D_DrawRectSolid(x, y, 0, w, h, c); }
static void button(float x, float y, float w, float h, u32 fill, u32 edge, const char *label, u32 ink = RGB(255, 255, 255)) {
    rect(x, y, w, h, edge);
    rect(x + 2, y + 2, w - 4, h - 4, fill);
    text(label, x + w / 2, y + h / 2 - 8, 0.55f, ink, true);
}
static bool hit(const touchPosition &t, int x, int y, int w, int h) {
    return t.px >= x && t.px < x + w && t.py >= y && t.py < y + h;
}

// Keyboard. Returns the button pressed: 0 = left, 1 = middle, 2 = right
static int ask(char *out, const char *hint, const char *left, const char *mid, const char *right) {
    SwkbdState kb;
    char typed[25];
    swkbdInit(&kb, SWKBD_TYPE_NORMAL, mid ? 3 : 2, 24);
    swkbdSetHintText(&kb, hint);
    swkbdSetInitialText(&kb, out);
    swkbdSetButton(&kb, SWKBD_BUTTON_LEFT, left, false);
    if (mid) swkbdSetButton(&kb, SWKBD_BUTTON_MIDDLE, mid, true);
    swkbdSetButton(&kb, SWKBD_BUTTON_RIGHT, right, true);
    SwkbdButton b = swkbdInputText(&kb, typed, sizeof(typed));
    if (b != SWKBD_BUTTON_LEFT && typed[0]) strcpy(out, typed);
    return b == SWKBD_BUTTON_RIGHT ? 2 : b == SWKBD_BUTTON_MIDDLE ? 1 : 0;
}
static void today(char *out) {
    time_t now = time(nullptr);
    strftime(out, 12, "%m/%d/%y", localtime(&now));
}
static int createWorld(const char *name, int mode, int diff, const WorldPicks &picks, int shader, unsigned seed) {
    if (count >= MAXW) return 0;
    memmove(worlds + 1, worlds, count * sizeof(World)); // newest first
    World &w = worlds[0];
    strcpy(w.name, name);
    today(w.date);
    w.mode = mode;
    w.diff = diff;
    w.noMods = !picks.painted && picks.packs.empty();
    w.shader = shader + 1;
    w.seed = seed; // the world shown in the photo
    count++;
    save();
    savePicks(seed, picks);
    return 1;
}
static void editWorld(int i) {
    char name[25];
    strcpy(name, worlds[i].name);
    int b = ask(name, "Rename or delete", "Cancel", "Delete", "Rename");
    if (b == 2) strcpy(worlds[i].name, name);
    if (b == 1) {
        char yes[25] = "";
        if (ask(yes, "Delete this world for good?", "No", nullptr, "Delete") != 2) return;
        char path[64];
        picksPath(path, sizeof(path), worlds[i].seed);
        remove(path);
        memmove(worlds + i, worlds + i + 1, (count - i - 1) * sizeof(World));
        count--;
    }
    if (b) save();
}

// 5x7 block letters
static const char *glyph(char c) {
    switch (c) {
        case 'B': return "11110100011000111110100011000111110";
        case 'L': return "10000100001000010000100001000011111";
        case 'O': return "01110100011000110001100011000101110";
        case 'C': return "01111100001000010000100001000001111";
        case 'K': return "10001100101010011000101001001010001";
        case 'W': return "10001100011000110101101011010101010";
        case 'R': return "11110100011000111110101001001010001";
        case 'D': return "11110100011000110001100011000111110";
    }
    return nullptr;
}
static void title(const char *s, float x, float y, float px, u32 color) {
    for (; *s; s++, x += 6 * px) {
        const char *g = glyph(*s);
        if (!g) continue;
        for (int i = 0; i < 35; i++)
            if (g[i] == '1') rect(x + (i % 5) * px, y + (i / 5) * px, px, px, color);
    }
}
// ---- 3D title panorama: you stand in a cherry grove and slowly turn around ----
// The 360 degree view is ray traced once at startup, then scrolled, so it runs smoothly.
#define PW 1024
#define PH 128
#define WS 96
#define WH 32
static u8 land[WS][WH][WS]; // 0 air, 1 grass, 2 dirt, 3 trunk, 4 blossom

static u32 hsh(int a, int b, int c) {
    u32 h = a * 374761393u + b * 668265263u + c * 2147483647u;
    h = (h ^ (h >> 13)) * 1274126177u;
    return h ^ (h >> 16);
}
static int ground(int x, int z) {
    float d = sqrtf((x - 48.0f) * (x - 48.0f) + (z - 48.0f) * (z - 48.0f));
    if (d < 22) return 6;                                               // flat meadow so whole trees show
    float h = 6 + 2 * sinf(x * 0.13f + 1) + 1.5f * cosf(z * 0.11f) + 1;
    if (z > 48 && abs(x - 48) < (z - 48) / 2) h = 5;                     // open valley toward the sunset
    return h < 5 ? 5 : (int)h;
}
static void plantTree(int x, int z) {
    int base = ground(x, z) + 1, top = base + 3 + hsh(x, z, 3) % 2;
    for (int y = base; y <= top; y++) land[x][y][z] = 3;
    for (int a = -3; a <= 3; a++)
        for (int b = -1; b <= 2; b++)
            for (int c = -3; c <= 3; c++) {
                int px = x + a, py = top + b, pz = z + c;
                if (a * a + c * c + b * b * 4 > 9 + (int)(hsh(px, py, pz) % 4) || land[px][py][pz]) continue;
                land[px][py][pz] = 4;
            }
}
static void buildLand() {
    for (int x = 0; x < WS; x++)
        for (int z = 0; z < WS; z++)
            for (int y = 0; y <= ground(x, z); y++) land[x][y][z] = y == ground(x, z) ? 1 : 2;
    for (int i = 0; i < 8; i++) {                                       // ring of trees around you
        float ang = (i + 0.5f) * 0.785398f, r = i % 2 ? 16 : 13;
        plantTree((int)(48.5f + sinf(ang) * r), (int)(48.5f + cosf(ang) * r));
    }
    for (int gx = 5; gx < WS - 8; gx += 9)                               // forest further away
        for (int gz = 5; gz < WS - 8; gz += 9) {
            int x = gx + hsh(gx, gz, 1) % 4, z = gz + hsh(gx, gz, 2) % 4;
            if ((x - 48) * (x - 48) + (z - 48) * (z - 48) < 576) continue;
            if (z > 48 && abs(x - 48) < (z - 48) / 2 + 3) continue;
            plantTree(x, z);
        }
    for (int x = 40; x <= 57; x++)                                      // pond toward the sunset
        for (int z = 54; z <= 68; z++)
            if ((x - 48) * (x - 48) + (z - 61) * (z - 61) * 2 < 75) {
                for (int y = 7; y < WH; y++) land[x][y][z] = 0;
                land[x][6][z] = 5;
            }
}
static float mix(float a, float b, float t) { return a + (b - a) * t; }
// is something between this point and the sun?
static bool inShadow(float x, float y, float z) {
    for (int i = 0; i < 40; i++) {
        x -= 0.2f; y += 0.27f; z += 0.4f;
        if (x < 0 || y >= WH || z >= WS) return false;
        int b = land[(int)x][(int)y][(int)z];
        if (b && b != 5) return true;
    }
    return false;
}
// color seen along one ray from o
static void trace(const float *o, float dx, float dy, float dz, float *out, bool mirror) {
    float d[3] = {dx, dy, dz}, next[3], delta[3];
    int p[3], step[3];
    for (int i = 0; i < 3; i++) {
        p[i] = (int)o[i];
        step[i] = d[i] < 0 ? -1 : 1;
        delta[i] = fabsf(d[i]) < 1e-5f ? 1e9f : fabsf(1 / d[i]);
        next[i] = (d[i] < 0 ? o[i] - p[i] : p[i] + 1 - o[i]) * delta[i];
    }
    // sky: blue above, orange near the horizon, brightest toward the sun
    float flat = sqrtf(dx * dx + dz * dz), up = dy / flat;
    float west = 0.5f + 0.5f * dz / flat;
    float t = up < 0 ? 1 : up > 0.3f ? 0 : 1 - up / 0.3f;
    t *= t;
    float sky[3] = {mix(88, mix(190, 250, west), t), mix(112, mix(140, 128, west), t), mix(178, mix(165, 70, west), t)};
    for (int i = 0; i < 3; i++) out[i] = sky[i];
    if (dz > 0 && fabsf(dx / dz) < 0.09f && fabsf(up - 0.1f) < 0.07f) { out[0] = 255; out[1] = 232; out[2] = 160; } // sun
    else if (up > 0.08f) {                                              // blocky clouds
        float k = 30 / up;
        int cx = (int)floorf(dx / flat * k / 9), cz = (int)floorf(dz / flat * k / 9);
        if (hsh(cx, cz, 9) % 6 == 0 && k < 220) { out[0] = 226; out[1] = 196; out[2] = 206; }
    }
    float glow = (dz / flat - 0.6f) / 0.4f - fabsf(up - 0.1f) * 2;      // halo around the sun
    if (glow > 0) { glow *= glow; out[0] += (255 - out[0]) * glow * 0.7f; out[1] += (200 - out[1]) * glow * 0.6f; }
    for (int n = 0; n < 160; n++) {
        int a = next[0] < next[1] ? (next[0] < next[2] ? 0 : 2) : (next[1] < next[2] ? 1 : 2);
        float dist = next[a];
        p[a] += step[a];
        next[a] += delta[a];
        if (p[0] < 0 || p[0] >= WS || p[1] < 0 || p[1] >= WH || p[2] < 0 || p[2] >= WS) break;
        int b = land[p[0]][p[1]][p[2]];
        if (!b) continue;
        float hx = o[0] + dx * dist, hy = o[1] + dy * dist, hz = o[2] + dz * dist;
        int u = (int)((a == 0 ? hz : hx) * 8), v = (int)((a == 1 ? hz : hy) * 8);
        u32 r = hsh(u, v, b + a * 7);
        int col[3] = {106, 152, 70};
        if (b == 1 && !(a == 1 && step[1] < 0) && !(hy - floorf(hy) > 0.75f)) b = 2; // grass sides
        if (b == 1 && hsh(u / 2, v / 2, 5) % 11 == 0) { col[0] = 240; col[1] = 170; col[2] = 212; } // fallen blossom
        if (b == 2) { col[0] = 122; col[1] = 84; col[2] = 58; }
        if (b == 3) { col[0] = 66; col[1] = 40; col[2] = 44; }
        if (b == 4) { col[0] = 226; col[1] = 138; col[2] = 184; if (r % 7 == 0) { col[0] = 255; col[1] = 196; col[2] = 224; } }
        float light = (a == 1 ? (step[1] < 0 ? 1.0f : 0.55f) : a == 0 ? 0.8f : 0.68f) * (0.86f + r % 16 / 100.0f);
        float warm[3] = {1.18f, 1.04f, 0.86f}, cool[3] = {0.82f, 0.76f, 0.86f};
        bool dark = inShadow(hx - dx * 0.02f, hy - dy * 0.02f, hz - dz * 0.02f);
        for (int i = 0; i < 3; i++) col[i] = (int)fminf(255, col[i] * (dark ? cool[i] : warm[i]));
        float fog = dist > 18 ? (dist - 18) / 42 : 0;
        if (fog > 0.85f) fog = 0.85f;
        for (int i = 0; i < 3; i++) out[i] = mix(fminf(255, col[i] * light), sky[i], fog);
        if (b == 5 && mirror && a == 1) {                               // water reflects, with ripples
            float from[3] = {hx, hy + 0.01f, hz}, back[3];
            float wave = 0.012f * sinf(hx * 5 + hz * 3) + 0.008f * sinf(hz * 9);
            trace(from, dx + wave, -dy + wave, dz, back, false);
            const float tint[3] = {40, 80, 130};
            for (int i = 0; i < 3; i++) out[i] = mix(tint[i], back[i], 0.7f);
        }
        break;
    }
}
static u16 panoPixel(int x, int y) {
    float ang = x * 6.2831853f / PW, f = PW / 6.2831853f;
    const float eye[3] = {48.5f, 9.6f, 48.5f};
    float c[3];
    trace(eye, sinf(ang), (68 - y) / f, cosf(ang), c, true);
    float edge = 1 - 0.18f * ((y - 60) / 60.0f) * ((y - 60) / 60.0f);    // soft darkening top and bottom
    return ((int)(c[0] * edge) >> 3) << 11 | ((int)(c[1] * edge) >> 2) << 5 | (int)(c[2] * edge) >> 3;
}
static C3D_Tex pano;
static void buildPanorama() {
    buildLand();
    C3D_TexInit(&pano, PW, PH, GPU_RGB565);
    C3D_TexSetFilter(&pano, GPU_NEAREST, GPU_NEAREST);
    u16 *tex = (u16 *)pano.data;
    for (int y = 0; y < PH; y++)
        for (int x = 0; x < PW; x++) { // 3DS textures are stored in 8x8 tiles in Z order
            int m = (x & 1) | (y & 1) << 1 | (x & 2) << 1 | (y & 2) << 2 | (x & 4) << 2 | (y & 4) << 3;
            tex[((y >> 3) * (PW >> 3) + (x >> 3)) * 64 + m] = panoPixel(x, y);
        }
    C3D_TexFlush(&pano);
}
static void scene(int frame, float left = 0) { // left: where this screen starts in the view
    static const Tex3DS_SubTexture sub = {PW, 120, 0, 1, 1, 1 - 120.0f / PH};
    C2D_Image img = {&pano, &sub};
    float x = -fmodf(frame * 0.7f, PW * 2.0f) - left;
    C2D_DrawImageAt(img, x, 0, 0, nullptr, 2, 2);
    C2D_DrawImageAt(img, x + PW * 2, 0, 0, nullptr, 2, 2); // wraps around
    for (int i = 0; i < 22; i++) {                                      // drifting petals
        float px = (i * 97 + frame / 2) % 400, py = (i * 53 + frame / 3) % 240;
        rect(px - left, py, 3, 3, RGB(255, 190, 220));
    }
}

// rounded box
static void pill(float x, float y, float w, float h, u32 c) {
    rect(x + 4, y, w - 8, h, c);
    rect(x + 2, y + 1, w - 4, h - 2, c);
    rect(x + 1, y + 2, w - 2, h - 4, c);
    rect(x, y + 4, w, h - 8, c);
}
static void blossom(float x, float y) {
    const u32 petal = RGB(255, 182, 210);
    rect(x + 3, y, 4, 4, petal); rect(x, y + 3, 4, 4, petal); rect(x + 6, y + 3, 4, 4, petal); rect(x + 3, y + 6, 4, 4, petal);
    rect(x + 3, y + 3, 4, 4, RGB(255, 220, 90));
}
// chunky pixel letters for the title screen (5 x 7, one number per row)
static const struct { char c; u8 row[7]; } menuFont[] = {
    {'<', {2,4,8,16,8,4,2}},
    {'>', {8,4,2,1,2,4,8}},
    {'_', {0,0,0,0,0,0,31}},
    {'(', {2,4,8,8,8,4,2}},
    {')', {8,4,2,2,2,4,8}},
    {'/', {1,1,2,4,8,16,16}},
    {'A', {14,17,17,31,17,17,17}},
    {'B', {30,17,17,30,17,17,30}},
    {'C', {14,17,16,16,16,17,14}},
    {'D', {30,17,17,17,17,17,30}},
    {'E', {31,16,16,30,16,16,31}},
    {'F', {31,16,16,30,16,16,16}},
    {'G', {14,17,16,23,17,17,14}},
    {'H', {17,17,17,31,17,17,17}},
    {'I', {14,4,4,4,4,4,14}},
    {'J', {7,2,2,2,2,18,12}},
    {'K', {17,18,20,24,20,18,17}},
    {'L', {16,16,16,16,16,16,31}},
    {'M', {17,27,21,21,17,17,17}},
    {'N', {17,25,21,19,17,17,17}},
    {'O', {14,17,17,17,17,17,14}},
    {'P', {30,17,17,30,16,16,16}},
    {'Q', {14,17,17,17,21,18,13}},
    {'R', {30,17,17,30,20,18,17}},
    {'S', {15,16,16,14,1,1,30}},
    {'T', {31,4,4,4,4,4,4}},
    {'U', {17,17,17,17,17,17,14}},
    {'V', {17,17,17,17,17,10,4}},
    {'W', {17,17,17,21,21,21,10}},
    {'X', {17,17,10,4,10,17,17}},
    {'Y', {17,17,10,4,4,4,4}},
    {'Z', {31,1,2,4,8,16,31}},
    {'-', {0,0,0,14,0,0,0}},
    {'?', {14,17,1,2,4,0,4}},
    {'&', {12,18,20,8,21,18,13}},
    {'!', {4,4,4,4,4,0,4}},
    {',', {0,0,0,0,0,4,8}},
    {'.', {0,0,0,0,0,0,4}},
    {'0', {14,17,19,21,25,17,14}},
    {'1', {4,12,4,4,4,4,14}},
    {'2', {14,17,1,2,4,8,31}},
    {'3', {30,1,1,14,1,1,30}},
    {'4', {2,6,10,18,31,2,2}},
    {'5', {31,16,30,1,1,17,14}},
    {'6', {6,8,16,30,17,17,14}},
    {'7', {31,1,2,4,8,8,8}},
    {'8', {14,17,17,14,17,17,14}},
    {'9', {14,17,17,15,1,2,12}},
    {':', {0,4,0,0,0,4,0}}};
static void pixelText(const char *s, float cx, float y, float px, u32 color, u32 low = 0) { // centered on cx, low = color of the bottom rows
    float x = floorf(cx - (strlen(s) * 7 - 2) * px / 2); // whole pixels stay crisp
    for (; *s; s++, x += 7 * px) {
        char c = toupper((unsigned char)*s);
        for (auto &g : menuFont) {
            if (g.c != c) continue;
            for (int r = 0; r < 7; r++)
                for (int k = 0; k < 5; k++)
                    if (g.row[r] & (16 >> k)) rect(x + k * px, y + r * px, px, px, low && r > 3 ? low : color);
        }
    }
}
static void woodButton(float x, float y, float w, float h, bool on, const char *label, float shift = 0) { // shift makes room for an icon
    pill(x + 2, y + 4, w, h, C2D_Color32(30, 15, 25, 110));              // shadow
    pill(x, y, w, h, on ? RGB(255, 232, 130) : RGB(74, 40, 34));          // border (gold when picked)
    pill(x + 3, y + 3, w - 6, h - 6, on ? RGB(150, 88, 50) : RGB(122, 74, 48)); // bottom edge
    pill(x + 3, y + 3, w - 6, h - 11, on ? RGB(232, 172, 108) : RGB(188, 128, 82));
    rect(x + 7, y + 5, w - 14, 2, on ? RGB(255, 222, 170) : RGB(224, 170, 118)); // shine
    if (w > 60) { blossom(x - 1, y - 2); blossom(x + w - 9, y + h - 9); }
    float px = 1, cx = x + w / 2 + shift, ty = floorf(y + h / 2 - 5);
    pixelText(label, cx + px, ty + px, px, RGB(80, 40, 30));
    pixelText(label, cx, ty, px, RGB(255, 248, 228));
}

// Marketplace: shaders bought with Play Coins, plus the free outfits
static u32 lit(const Shader &fx, int r, int g, int b) { // a color as it looks under a shader's light
    int c[3] = {r * fx.v[0] / 100, g * fx.v[1] / 100, b * fx.v[2] / 100};
    for (int i = 0; i < 3; i++) if (c[i] > 255) c[i] = 255;
    return RGB(c[0], c[1], c[2]);
}
// little blocky landscape in a shader's colors
static void landscape(float x, float y, float w, float h, const Shader &fx) {
    for (int i = 0; i < 8; i++) {                                       // sky fading into the horizon
        int c[3];
        for (int k = 0; k < 3; k++) c[k] = fx.v[3 + k] + (fx.v[6 + k] - fx.v[3 + k]) * i / 7;
        rect(x, y + i * h / 10, w, h / 10 + 1, RGB(c[0], c[1], c[2]));
    }
    rect(x + w * 0.70f, y + h * 0.18f, h * 0.18f, h * 0.18f, fx.v[2] > 110 ? RGB(235, 238, 255) : RGB(255, 240, 170));
    for (int i = 0; i < 12; i++) {                                      // hills
        float top = h * (0.62f - ((i * 5) % 7) * 0.025f);
        rect(x + i * w / 12, y + top, w / 12 + 1, h - top, lit(fx, 86, 142, 70));
    }
    rect(x, y + h * 0.76f, w, h * 0.24f, lit(fx, 112, 176, 78));
    rect(x + w * 0.42f, y + h * 0.84f, w * 0.38f, h * 0.16f, lit(fx, 70, 130, 210)); // pond
    for (int i = 0; i < 2; i++) {                                       // cherry trees
        float tx = x + w * (i ? 0.84f : 0.2f), u = h * (i ? 0.08f : 0.1f), base = y + h * 0.82f;
        rect(tx - u * 0.35f, base - u * 3, u * 0.7f, u * 3, lit(fx, 100, 66, 50));
        rect(tx - u * 2, base - u * 4.6f, u * 4, u * 2, lit(fx, 236, 146, 186));
        rect(tx - u * 1.2f, base - u * 5.6f, u * 2.4f, u, lit(fx, 252, 180, 210));
    }
}
// big banner: a preview of the shader. small card: only its icon
static void packArt(float x, float y, float w, float h, const Shader &fx) {
    if (h > 100) { landscape(x, y, w, h, fx); return; }
    static C3D_Tex tex;
    static bool ok = bw::petTexture(&tex, aetherIcon, 64);
    static const Tex3DS_SubTexture whole = {64, 64, 0, 1, 1, 0};
    C2D_Image img = {&tex, &whole};
    if (ok) C2D_DrawImageAt(img, x + 2, y, 0, nullptr, h / 64, h / 64);
}
static void wearOutfit(int i) { // copies outfit i into the skin
    for (int p = 0; p < 3; p++)
        for (int k = 0; k < 64; k++) {
            char c = outfits[i][p][k];
            skin[p][k] = c >= 'a' ? c - 'a' + 10 : c - '0';
        }
}
static void coin(float x, float y) {
    rect(x, y, 10, 10, RGB(190, 130, 20));
    rect(x + 2, y + 2, 6, 6, RGB(255, 214, 60));
}
// shared look of the shop screens, matching the title screen
#define PLUM RGB(110, 52, 72)
#define CREAM RGB(255, 244, 222)
#define PINK RGB(255, 178, 204)
#define GOLD RGB(255, 232, 130)
#define LEAFGREEN RGB(92, 164, 72)
static void card(float x, float y, float w, float h, u32 edge) { // cream card with a soft shadow
    pill(x + 2, y + 3, w, h, C2D_Color32(40, 15, 35, 110));
    pill(x, y, w, h, edge);
    pill(x + 3, y + 3, w - 6, h - 6, CREAM);
}
static void heading(const char *s, float cx, float y, float px) { // cream letters with a plum outline
    for (int dx = -1; dx <= 1; dx += 2)
        for (int dy = -1; dy <= 1; dy += 2) pixelText(s, cx + dx * px / 2, y + dy * px / 2, px, PLUM);
    pixelText(s, cx, y, px, CREAM, PINK);
}
static void note(const char *s, float cx, float y) { // message in a plum ribbon
    if (!*s) return;
    float wide = strlen(s) * 7 + 20;
    pill(cx - wide / 2, y, wide, 19, C2D_Color32(110, 52, 72, 225));
    pixelText(s, cx, y + 6, 1, RGB(255, 255, 255));
}
static void tag(float x, float y, float w, const char *label, u32 fill) { // small colored label
    pill(x, y, w, 15, fill);
    pixelText(label, x + w / 2, y + 4, 1, RGB(255, 255, 255));
}
static void priceTag(float x, float y, int price) {
    char s[16];
    snprintf(s, sizeof(s), "%d", price);
    pill(x, y, 48, 15, PLUM);
    coin(x + 5, y + 3);
    pixelText(s, x + 31, y + 4, 1, GOLD);
}
// Free critters: tap one to let it into your worlds or send it home
static void runCritters(C3D_RenderTarget *top, C3D_RenderTarget *bottom) {
    using namespace bw;
    const char *msg = "Tap a critter";
    int frame = 0;
    loadCritters();
    while (aptMainLoop()) {
        hidScanInput();
        u32 down = hidKeysDown();
        touchPosition t = {};
        if (down & KEY_TOUCH) hidTouchRead(&t);
        bool touched = down & KEY_TOUCH;
        if ((down & (KEY_B | KEY_START)) || (touched && hit(t, 0, 0, 40, 30))) break;
        for (int i = 0; touched && i < CRITTERS; i++)
            if (hit(t, 8 + (i % 2) * 156, 40 + (i / 2) * 62, 148, 54)) {
                critterOn ^= 1 << i;
                msg = !saveCritters() ? "Could not save" : (critterOn & (1 << i)) ? "It will visit your older worlds" : "Sent home";
            }
        C3D_FrameBegin(C3D_FRAME_SYNCDRAW);
        frame++;
        C2D_TargetClear(top, PINK);
        C2D_SceneBegin(top);
        scene(frame);
        heading("CRITTERS", 200, 14, 4);
        for (int i = 0; i < CRITTERS; i++) { // front view, drawn from the same boxes
            float cx = 35 + i * 66;
            card(cx - 31, 62, 62, 126, critterOn & (1 << i) ? GOLD : PLUM);
            for (const Part &p : critterParts[i])
                if (p.b[3] > p.b[0]) {
                    const u8 *col = critterPal[p.c];
                    rect(cx + p.b[0] * 75, 160 - p.b[4] * 75, (p.b[3] - p.b[0]) * 75, (p.b[4] - p.b[1]) * 75, RGB(col[0], col[1], col[2]));
                }
            pixelText(critterNames[i], cx, 172, 1, PLUM);
        }
        note(msg, 200, 208);
        C2D_TargetClear(bottom, PINK);
        C2D_SceneBegin(bottom);
        scene(frame, 40);
        woodButton(4, 4, 32, 24, false, "<");
        heading("FREE CRITTERS", 176, 9, 2);
        for (int i = 0; i < CRITTERS; i++) {
            bool on = critterOn & (1 << i);
            float x = 8 + (i % 2) * 156, y = 40 + (i / 2) * 62;
            card(x, y, 148, 54, on ? GOLD : PLUM);
            pixelText(critterNames[i], x + 74, y + 12, 2, PLUM);
            tag(x + 50, y + 32, 48, on ? "On" : "Off", on ? LEAFGREEN : RGB(170, 130, 140));
        }
        C3D_FrameEnd(0);
    }
}
// Skins section: buy the pack once with Play Coins, then pick any of its skins
static void runSkinShop(C3D_RenderTarget *top, C3D_RenderTarget *bottom) {
    static const Tex3DS_SubTexture whole = {64, 64, 0, 1, 1, 0};
    C3D_Tex tex;
    bool hasIcon = bw::petTexture(&tex, iceIcon, 64);
    int n = 0, wallet = playCoins(0), frame = 0;
    const char *msg = "";
    char s[48];
    while (aptMainLoop()) {
        hidScanInput();
        u32 down = hidKeysDown();
        touchPosition t = {};
        if (down & KEY_TOUCH) hidTouchRead(&t);
        bool touched = down & KEY_TOUCH, have = owned & ICE_OWNED;
        if ((down & (KEY_B | KEY_START)) || (touched && hit(t, 0, 0, 40, 30))) break;
        if (have && ((down & KEY_LEFT) || (touched && hit(t, 8, 130, 60, 44)))) { n = (n + ICE_SKINS - 1) % ICE_SKINS; msg = ""; }
        if (have && ((down & KEY_RIGHT) || (touched && hit(t, 252, 130, 60, 44)))) { n = (n + 1) % ICE_SKINS; msg = ""; }
        if ((down & KEY_A) || (touched && hit(t, 80, 185, 160, 44))) {
            if (!have) {
                int left = playCoins(ICE_PRICE);
                if (left < 0) {
                    wallet = playCoins(0);
                    msg = wallet < 0 ? "Could not read Play Coins" : wallet < ICE_PRICE ? "Not enough Play Coins. Go walk!" : "Could not pay";
                } else {
                    wallet = left;
                    owned |= ICE_OWNED;
                    saveShop();
                    playSfx(SFX_COIN);
                    msg = "Bought! Pick a skin";
                }
            } else { // wearing replaces the skin you painted
                wearIce(n);
                msg = "Could not save";
                if (FILE *f = fopen(SKIN_FILE, "wb")) {
                    fullOn = false; // this replaces an imported skin
                    if (fwrite(skin, sizeof(skin), 1, f) == 1 && saveFullSkin()) msg = "Now wearing it!";
                    fclose(f);
                }
            }
        }
        have = owned & ICE_OWNED;

        C3D_FrameBegin(C3D_FRAME_SYNCDRAW);
        frame++;
        C2D_TargetClear(top, PINK);
        C2D_SceneBegin(top);
        scene(frame);
        heading("ICE KINGDOM", 200, 14, 4);
        card(30, 50, 150, 150, PLUM);
        if (hasIcon) {
            C2D_Image img = {&tex, &whole};
            C2D_DrawImageAt(img, 41, 61, 0, nullptr, 2, 2);
        }
        card(220, 50, 150, 150, GOLD);
        rect(226, 52, 138, 146, RGB(44, 44, 48)); // dark backdrop, so white parts of a skin stay visible
        u8 mine[3][64];
        memcpy(mine, skin, sizeof(skin));
        wearIce(n);
        drawSkin(295, 54, 1.6f);
        memcpy(skin, mine, sizeof(skin));
        note(msg, 200, 210);

        C2D_TargetClear(bottom, PINK);
        C2D_SceneBegin(bottom);
        scene(frame, 40);
        woodButton(4, 4, 32, 24, false, "<");
        heading("SKINS", 110, 9, 2);
        if (wallet < 0) strcpy(s, "--");
        else snprintf(s, sizeof(s), "%d", wallet);
        card(232, 4, 84, 24, PLUM);
        coin(241, 11);
        text(s, 258, 8, 0.5f, PLUM);
        card(80, 36, 160, 84, PLUM);
        if (hasIcon) {
            C2D_Image img = {&tex, &whole};
            C2D_DrawImageAt(img, 128, 46, 0, nullptr, 1, 1);
        }
        if (have) {
            snprintf(s, sizeof(s), "Skin %d / %d", n + 1, ICE_SKINS);
            note(s, 160, 142);
            woodButton(8, 130, 60, 44, false, "<");
            woodButton(252, 130, 60, 44, false, ">");
            woodButton(80, 185, 160, 40, true, "Wear (A)");
        } else {
            note("Ice Kingdom: 80 skins", 160, 142);
            snprintf(s, sizeof(s), "Buy: %d (A)", ICE_PRICE);
            woodButton(80, 185, 160, 40, true, s);
        }
        C3D_FrameEnd(0);
    }
    C3D_FrameBegin(C3D_FRAME_SYNCDRAW); // wait for the GPU before freeing
    C3D_FrameEnd(0);
    if (hasIcon) C3D_TexDelete(&tex);
}
// Myths & Legends: browse the 7 packs and wear any of the original skins
static void runMyths(C3D_RenderTarget *top, C3D_RenderTarget *bottom) {
    static const Tex3DS_SubTexture whole = {64, 64, 0, 1, 1, 0};
    static const Tex3DS_SubTexture coverPart = {COVER_W, COVER_H, 0, 1, COVER_W / 256.0f, 1 - COVER_H / 128.0f};
    C3D_Tex atlas, iconTex, coverTex;
    bool hasAtlas = C3D_TexInit(&atlas, 128, 32, GPU_RGBA8);
    if (hasAtlas) C3D_TexSetFilter(&atlas, GPU_NEAREST, GPU_NEAREST);
    bool hasIcon = bw::petTexture(&iconTex, mythIcon, 64);
    bool hasCover = C3D_TexInit(&coverTex, 256, 128, GPU_RGB565);
    if (hasCover) {
        u16 *out = (u16 *)coverTex.data;
        for (int y = 0; y < COVER_H; y++)
            for (int x = 0; x < COVER_W; x++) out[texelAt(x, y, 256)] = egyptCover[y * COVER_W + x];
        C3D_TexFlush(&coverTex);
    }
    int pack = 0, sel = 0, loaded = -1, frame = 0;
    const char *msg = "";
    while (aptMainLoop()) {
        hidScanInput();
        u32 down = hidKeysDown();
        touchPosition t = {};
        if (down & KEY_TOUCH) hidTouchRead(&t);
        bool touched = down & KEY_TOUCH;
        if ((down & (KEY_B | KEY_START)) || (touched && hit(t, 0, 0, 40, 28))) break;
        int turn = 0;
        if ((down & KEY_L) || (touched && hit(t, 0, 28, 44, 28))) turn = MYTH_PACKS - 1;
        if ((down & KEY_R) || (touched && hit(t, 276, 28, 44, 28))) turn = 1;
        if (turn) { pack = (pack + turn) % MYTH_PACKS; sel = 0; msg = ""; }
        if (down & KEY_LEFT) { sel = (sel + 7) % 8; msg = ""; }
        if (down & KEY_RIGHT) { sel = (sel + 1) % 8; msg = ""; }
        if (down & (KEY_UP | KEY_DOWN)) { sel = (sel + 4) % 8; msg = ""; }
        for (int i = 0; touched && i < 8; i++)
            if (hit(t, 8 + (i % 4) * 78, 58 + (i / 4) * 76, 74, 74)) { sel = i; msg = ""; }
        if ((down & KEY_A) || (touched && hit(t, 80, 212, 160, 28))) {
            msg = "Could not wear it";
            if (readMyth(pack * 8 + sel)) {
                fullOn = true;
                msg = saveFullSkin() ? "Now wearing it!" : "Could not save";
            }
        }

        C3D_FrameBegin(C3D_FRAME_SYNCDRAW); // the GPU is done with the last frame here
        frame++;
        if (hasAtlas && loaded != pack) { mythAtlas(&atlas, pack); loaded = pack; }
        auto figure = [&](int i, float x, float y, float s) {
            Tex3DS_SubTexture part = {16, 32, i / 8.0f, 1, (i + 1) / 8.0f, 0};
            C2D_Image img = {&atlas, &part};
            if (hasAtlas) C2D_DrawImageAt(img, x, y, 0, nullptr, s, s);
        };
        C2D_TargetClear(top, PINK);
        C2D_SceneBegin(top);
        scene(frame);
        heading(mythPacks[pack], 200, 16, 2);
        card(30, 46, 150, 156, PLUM);
        if (!strcmp(mythPacks[pack], "Egyptian Myths") && hasCover) {
            C2D_Image img = {&coverTex, &coverPart};
            C2D_DrawImageAt(img, 34, 84, 0);
        } else if (hasIcon) {
            C2D_Image img = {&iconTex, &whole};
            C2D_DrawImageAt(img, 41, 60, 0, nullptr, 2, 2);
        }
        card(220, 46, 150, 156, GOLD);
        rect(226, 52, 138, 144, RGB(44, 44, 48));
        figure(sel, 259, 52, 4.5f);
        note(*msg ? msg : mythNames[pack * 8 + sel], 200, 212);

        C2D_TargetClear(bottom, PINK);
        C2D_SceneBegin(bottom);
        scene(frame, 40);
        woodButton(4, 4, 32, 22, false, "<");
        heading("MYTHS", 160, 8, 2);
        woodButton(8, 31, 32, 22, false, "<");
        woodButton(280, 31, 32, 22, false, ">");
        note(mythPacks[pack], 160, 33);
        for (int i = 0; i < 8; i++) {
            float x = 8 + (i % 4) * 78, y = 58 + (i / 4) * 76;
            card(x, y, 74, 74, sel == i ? GOLD : PLUM);
            figure(i, x + 21, y + 5, 2);
        }
        woodButton(80, 214, 160, 22, true, "Wear (A)");
        C3D_FrameEnd(0);
    }
    C3D_FrameBegin(C3D_FRAME_SYNCDRAW); // wait for the GPU before freeing
    C3D_FrameEnd(0);
    if (hasAtlas) C3D_TexDelete(&atlas);
    if (hasIcon) C3D_TexDelete(&iconTex);
    if (hasCover) C3D_TexDelete(&coverTex);
}
static void runMarket(C3D_RenderTarget *top, C3D_RenderTarget *bottom) {
    const char *names[SHADERS] = {"Aether Glow"};
    const char *about[SHADERS] = {"Golden glow,\nteal skies"};
    const int price[SHADERS] = {300};
    const char *wear[4] = {"Gardener", "Cherry Red", "Night Blue", "Farmer"};
    const char *msg = "Tap a card to see it";
    int tab = 0, sel = 0; // tab 0 = shaders, 1 = outfits
    char s[48];
    int wallet = playCoins(0); // -1 if they cannot be read
    int photo = 0, loaded = -1, frame = 0;  // which preview picture is showing
    C3D_Tex photoTex;
    bool hasPhoto = C3D_TexInit(&photoTex, 512, 256, GPU_RGB565);
    static const Tex3DS_SubTexture photoPart = {PHOTO_W, PHOTO_H, 0, 1, PHOTO_W / 512.0f, 1 - PHOTO_H / 256.0f};
    while (aptMainLoop()) {
        hidScanInput();
        u32 down = hidKeysDown();
        touchPosition t = {};
        if (down & KEY_TOUCH) hidTouchRead(&t);
        bool touched = down & KEY_TOUCH;
        if ((down & (KEY_B | KEY_START)) || (touched && hit(t, 0, 0, 34, 28))) break;
        if (touched && hit(t, 0, 114, 38, 40)) { runCritters(top, bottom); continue; }
        if (touched && hit(t, 0, 198, 38, 42)) { runMyths(top, bottom); continue; }
        if (touched && hit(t, 0, 156, 38, 40)) { runSkinShop(top, bottom); wallet = playCoins(0); continue; }
        int newTab = tab;
        if (down & (KEY_L | KEY_R)) newTab = 1 - tab;
        if (touched && hit(t, 0, 30, 38, 40)) newTab = 0;
        if (touched && hit(t, 0, 72, 38, 40)) newTab = 1;
        if (newTab != tab) { tab = newTab; sel = 0; msg = "Tap a card to see it"; }
        if (!tab && ((down & KEY_LEFT) || (touched && hit(t, 42, 130, 50, 36)))) photo = (photo + PHOTOS - 1) % PHOTOS;
        if (!tab && ((down & KEY_RIGHT) || (touched && hit(t, 266, 130, 50, 36)))) photo = (photo + 1) % PHOTOS;
        int cards = tab ? 4 : SHADERS, cols = tab ? 2 : 1, cardW = tab ? 134 : 272, rowStep = 96;
        for (int i = 0; touched && i < cards; i++) {
            if (!hit(t, 42 + (i % cols) * 138, 48 + (i / cols) * rowStep, cardW, tab ? 92 : 72)) continue;
            if (sel != i) { // first tap only shows it
                sel = i;
                msg = tab ? "Tap again to wear it" : (owned & shaderBit(i)) ? "Tap again to use it" : "Tap again to buy it";
                continue;
            }
            if (tab) { // wearing replaces the skin you painted
                wearOutfit(i);
                msg = "Could not save";
                if (FILE *f = fopen(SKIN_FILE, "wb")) {
                    fullOn = false; // this replaces an imported skin
                    if (fwrite(skin, sizeof(skin), 1, f) == 1 && saveFullSkin()) msg = "Now wearing it!";
                    fclose(f);
                }
                continue;
            }
            if (!(owned & shaderBit(i))) {
                int left = playCoins(price[i]);
                if (left < 0) {
                    wallet = playCoins(0);
                    msg = wallet < 0 ? "Could not read Play Coins" : wallet < price[i] ? "Not enough Play Coins. Go walk!" : "Could not pay";
                    continue;
                }
                wallet = left;
                owned |= shaderBit(i);
                playSfx(SFX_COIN);
                shaderPick = i + 1;
                msg = "Bought! Open a world";
            } else {
                shaderPick = shaderPick == i + 1 ? 0 : i + 1;
                msg = shaderPick ? "Shader on" : "Shader off";
            }
            saveShop();
        }

        C3D_FrameBegin(C3D_FRAME_SYNCDRAW);
        frame++;
        // top screen: the featured item and its details
        C2D_TargetClear(top, PINK);
        C2D_SceneBegin(top);
        scene(frame);
        u8 mine[3][64];
        memcpy(mine, skin, sizeof(skin));
        heading(tab ? wear[sel] : names[sel], 139, 12, 3);
        pill(7, 44, 272, 157, C2D_Color32(40, 15, 35, 110));
        pill(4, 40, 270, 155, PLUM);
        if (tab == 0) { // screenshots, like a store page
            if (hasPhoto && loaded != photo) { loadPhoto(&photoTex, photo); loaded = photo; }
            if (hasPhoto) {
                C2D_Image img = {&photoTex, &photoPart};
                C2D_DrawImageAt(img, 8, 44, 0);
            }
        } else {
            rect(8, 44, 262, 147, RGB(170, 215, 245));
            rect(8, 160, 262, 31, RGB(112, 176, 78));
            wearOutfit(sel);
            drawSkin(139, 48, 1.55f);
            memcpy(skin, mine, sizeof(skin));
        }
        card(284, 40, 110, 155, GOLD);
        pixelText(tab ? "Outfit" : "Shader", 339, 52, 2, PLUM);
        text(tab ? "A new look\nfor your\ncharacter" : about[sel], 294, 76, 0.45f, PLUM);
        text(tab ? "By BlockWorld3D" : "Pictures are from\nthe original pack", 294, 122, 0.36f, RGB(160, 100, 120));
        if (tab) tag(315, 170, 48, "Free", LEAFGREEN);
        else if (owned & shaderBit(sel)) tag(311, 170, 56, shaderPick == sel + 1 ? "In use" : "Owned", LEAFGREEN);
        else priceTag(315, 170, price[sel]);
        note(msg, 200, 210);

        // bottom screen: header, side menu and cards
        C2D_TargetClear(bottom, PINK);
        C2D_SceneBegin(bottom);
        scene(frame, 40);
        woodButton(4, 4, 30, 22, false, "<");
        heading("MARKET", 134, 8, 2);
        card(232, 3, 84, 24, PLUM);
        coin(241, 10);
        if (wallet < 0) strcpy(s, "--");
        else snprintf(s, sizeof(s), "%d", wallet);
        text(s, 258, 7, 0.5f, PLUM);
        for (int i = 0; i < 5; i++) card(2, 32 + i * 42, 35, 38, i < 2 && tab == i ? GOLD : PLUM);
        rect(9, 40, 20, 22, RGB(120, 190, 255));   // shader icon: sun over grass
        rect(19, 43, 7, 7, RGB(255, 214, 60));
        rect(9, 53, 20, 9, RGB(90, 170, 60));
        rect(14, 80, 10, 10, RGB(230, 175, 135));  // outfit icon: a little person
        rect(12, 90, 14, 12, RGB(235, 120, 160));
        rect(13, 102, 12, 7, RGB(65, 60, 160));
        rect(9, 127, 20, 18, RGB(80, 170, 235));   // critter icon
        rect(13, 132, 4, 4, PLUM);
        rect(21, 132, 4, 4, PLUM);
        rect(9, 171, 20, 14, RGB(110, 180, 235));  // skin pack icon: an ice crown
        for (int i = 0; i < 3; i++) rect(9 + i * 8, 164, 4, 7, RGB(110, 180, 235));
        for (int i = 0; i < 4; i++) rect(18 - i * 4, 210 + i * 5, 4 + i * 8, 5, RGB(214, 160, 60)); // myths icon: a pyramid
        note(tab ? "Outfits: dress up" : "Shaders for your worlds", 179, 29);
        for (int i = 0; i < cards; i++) {
            float x = 42 + (i % cols) * 138, y = 48 + (i / cols) * rowStep;
            if (tab == 0) {
                card(x, y + 4, cardW, 68, sel == i ? GOLD : PLUM);
                packArt(x + 10, y + 14, 48, 48, shaderPacks[i]);
                pixelText(names[i], x + 150, y + 19, 2, PLUM);
                if (owned & shaderBit(i)) tag(x + 122, y + 46, 56, shaderPick == i + 1 ? "In use" : "Owned", LEAFGREEN);
                else priceTag(x + 126, y + 46, price[i]);
            } else {
                card(x, y, cardW, 92, sel == i ? GOLD : PLUM);
                rect(x + 6, y + 6, 122, 56, RGB(170, 215, 245));
                rect(x + 6, y + 50, 122, 12, RGB(112, 176, 78));
                wearOutfit(i);
                drawSkin(x + 67, y + 9, 0.56f);
                memcpy(skin, mine, sizeof(skin));
                pixelText(wear[i], x + 67, y + 66, 1, PLUM);
                tag(x + 43, y + 75, 48, "Free", LEAFGREEN);
            }
        }
        if (tab == 0) { // flip through the pictures
            woodButton(42, 130, 50, 36, false, "<");
            woodButton(266, 130, 50, 36, false, ">");
            snprintf(s, sizeof(s), "Picture %d of %d", photo + 1, PHOTOS);
            note(s, 179, 139);
            for (int i = 0; i < PHOTOS; i++) pill(179 - PHOTOS * 7 + i * 14, 176, 10, 10, i == photo ? GOLD : PLUM);
        }
        C3D_FrameEnd(0);
    }
    C3D_FrameBegin(C3D_FRAME_SYNCDRAW); // wait for the GPU before freeing
    C3D_FrameEnd(0);
    if (hasPhoto) C3D_TexDelete(&photoTex);
}

// icons of the add-ons, for the list on the Create screen
struct PackIcon { C3D_Tex tex; bool ok; };
static std::vector<PackIcon> icons;
static void freeIcons() {
    for (PackIcon &i : icons)
        if (i.ok) C3D_TexDelete(&i.tex);
    icons.clear();
}
static void loadIcons(const std::vector<std::string> &packs) {
    freeIcons();
    icons.resize(packs.size());
    static unsigned char pix[32 * 32 * 4];
    for (size_t i = 0; i < packs.size(); i++) {
        icons[i].ok = false;
        std::string path = std::string(PACKS_DIR) + "/" + packs[i] + "/icon.bin";
        if (FILE *f = fopen(path.c_str(), "rb")) {
            icons[i].ok = fread(pix, sizeof(pix), 1, f) == 1 && bw::petTexture(&icons[i].tex, pix, 32);
            fclose(f);
        }
    }
}

// a small picture at the left of a title button
static void menuIcon(int i, float x, float y) {
    if (i == 0) C2D_DrawTriangle(x + 3, y, RGB(120, 220, 90), x + 3, y + 18, RGB(120, 220, 90), x + 19, y + 9, RGB(120, 220, 90), 0);
    if (i == 1) { // coin
        C2D_DrawCircleSolid(x + 10, y + 9, 0, 9, RGB(245, 190, 50));
        rect(x + 8, y + 4, 4, 10, RGB(255, 232, 130));
    }
    if (i == 2) { // grass block
        rect(x + 1, y, 18, 18, RGB(140, 96, 62));
        rect(x + 1, y, 18, 6, RGB(104, 188, 76));
    }
    if (i == 6) { // gear
        const u32 c = RGB(225, 225, 232);
        rect(x + 7, y, 6, 18, c); rect(x + 1, y + 6, 18, 6, c); rect(x + 4, y + 3, 12, 12, c);
        rect(x + 7, y + 6, 6, 6, RGB(110, 80, 70));
    }
    if (i == 7) { // box
        rect(x + 2, y + 2, 16, 15, RGB(120, 190, 240));
        rect(x + 2, y + 2, 16, 4, RGB(190, 228, 255));
        rect(x + 8, y + 2, 4, 15, RGB(255, 225, 100));
    }
}

// what you have, in three separate lists: Mods (Java .jar and painted blocks), Add-ons, Shaders
static void runAddonList(C3D_RenderTarget *top, C3D_RenderTarget *bottom) {
    const char *tabName[3] = {"Mods", "Add-ons", "Shaders"};
    const char *shaderName[SHADERS] = {"Aether"};
    std::vector<std::string> packs; // the rows of the open tab
    std::vector<int> shaders;       // which shader each row is, on the Shaders tab
    int tab = 0, frame = 0;
    auto fill = [&]() {
        packs.clear();
        shaders.clear();
        if (tab == 2) {
            for (int i = 0; i < SHADERS; i++)
                if (owned & shaderBit(i)) { packs.push_back(shaderName[i]); shaders.push_back(i); }
            freeIcons();
            icons.resize(packs.size());
            for (auto &icon : icons) icon.ok = false;
            return;
        }
        for (int i = 0; tab == 0 && i < 9; i++) {
            char path[128];
            snprintf(path, sizeof(path), "%s/block%d.bin", MODS_DIR, i);
            if (FILE *file = fopen(path, "rb")) { fclose(file); packs.push_back("My painted blocks"); break; }
        }
        for (const std::string &name : listPacks()) {
            FILE *file = fopen((std::string(PACKS_DIR) + "/" + name + "/java.txt").c_str(), "r");
            if (file) fclose(file);
            if ((file != nullptr) == (tab == 0)) packs.push_back(name);
        }
        loadIcons(packs);
    };
    fill();
    int sel = 0;
    while (aptMainLoop()) {
        hidScanInput();
        u32 down = hidKeysDown();
        touchPosition t = {};
        if (down & KEY_TOUCH) hidTouchRead(&t);
        bool touched = down & KEY_TOUCH;
        if ((down & (KEY_B | KEY_START)) || (touched && hit(t, 4, 4, 32, 28))) break;
        int newTab = tab;
        if (down & KEY_RIGHT) newTab = (tab + 1) % 3;
        if (down & KEY_LEFT) newTab = (tab + 2) % 3;
        for (int i = 0; touched && i < 3; i++)
            if (hit(t, 40 + i * 92, 4, 90, 28)) newTab = i;
        if (newTab != tab) { tab = newTab; fill(); sel = 0; }
        int count = (int)packs.size(), pages = count ? (count + 3) / 4 : 1;
        if ((down & KEY_DOWN) && sel + 1 < count) sel++;
        if ((down & KEY_UP) && sel > 0) sel--;
        if (((down & KEY_R) || (touched && hit(t, 8, 204, 304, 30))) && count) sel = (sel / 4 + 1) % pages * 4;
        int first = sel / 4 * 4;
        for (int i = 0; touched && i < 4 && first + i < count; i++)
            if (hit(t, 8, 40 + i * 40, 304, 36)) {
                sel = first + i;
                if (tab == 2) down |= KEY_A; // tapping a shader turns it on or off
            }
        if (tab == 2 && count && (down & KEY_A)) {
            shaderPick = shaderPick == shaders[sel] + 1 ? 0 : shaders[sel] + 1;
            saveShop();
        }
        first = sel / 4 * 4;

        C3D_FrameBegin(C3D_FRAME_SYNCDRAW);
        const u32 plum = RGB(110, 52, 72), cream = RGB(255, 244, 222), pink = RGB(255, 178, 204), gold = RGB(255, 232, 130),
                  shadow = C2D_Color32(40, 15, 35, 110);
        frame++;
        auto card = [&](float x, float y, float w, float h, u32 edge) { // cream card with a soft shadow
            pill(x + 3, y + 4, w, h, shadow);
            pill(x, y, w, h, edge);
            pill(x + 3, y + 3, w - 6, h - 6, cream);
        };
        auto icon = [&](int at, float x, float y, float size) { // its picture, or its first letter
            static const Tex3DS_SubTexture whole = {32, 32, 0, 1, 1, 0};
            if (icons[at].ok) {
                C2D_Image img = {&icons[at].tex, &whole};
                C2D_DrawImageAt(img, x, y, 0, nullptr, size / 32, size / 32);
            } else {
                char letter[2] = {packs[at][0], 0};
                pill(x, y, size, size, pink);
                pixelText(letter, x + size / 2, y + size / 2 - 7, 2, plum);
            }
        };

        C2D_TargetClear(top, pink);
        C2D_SceneBegin(top);
        scene(frame);
        pixelText("MY ADD-ONS", 204, 103, 4, shadow);
        for (int dx = -2; dx <= 2; dx += 4)
            for (int dy = -2; dy <= 2; dy += 4) pixelText("MY ADD-ONS", 200 + dx, 99 + dy, 4, plum);
        pixelText("MY ADD-ONS", 200, 99, 4, cream, pink);

        C2D_TargetClear(bottom, pink);
        C2D_SceneBegin(bottom);
        scene(frame, 40);
        woodButton(4, 4, 32, 28, false, "<");
        for (int i = 0; i < 3; i++) woodButton(40 + i * 92, 4, 88, 28, tab == i, tabName[i]);
        for (int i = 0; i < 4 && first + i < count; i++) {
            float y = 40 + i * 40;
            bool on = first + i == sel;
            card(8, y, 302, 35, on ? gold : plum);
            icon(first + i, 16, y + 4, 27);
            const std::string &name = packs[first + i];
            pixelText(name.c_str(), 52 + (name.size() * 7 - 2) / 2.0f, y + 14, 1, plum);
            if (tab == 2 && shaderPick == shaders[first + i] + 1) pixelText("In use", 262, y + 14, 1, plum);
            if (on) blossom(290, y + 13);
        }
        if (pages > 1) {
            char s[32];
            snprintf(s, sizeof(s), "More (%d/%d)", sel / 4 + 1, pages);
            woodButton(8, 204, 302, 28, false, s);
        }
        C3D_FrameEnd(0);
    }
}

// color of one pixel in the world photo (256x96 camera, looking across the new world)
static void photoPixel(int x, int y, u8 *out) {
    using namespace bw;
    float o[3] = {W / 2 + 0.5f, 28.5f, 0.5f}, d[3] = {(x - 100) / 130.0f, (-20 - y) / 130.0f, 1};
    Hit h = trace(o, d, 110);
    float col[3] = {150 + y * 0.9f, 185 + y * 0.4f, 235}; // sky
    if (h.block) {
        const u8 c[8][3] = {{0,0,0}, {108,170,66}, {134,95,62}, {132,132,138}, {105,76,45}, {236,150,188}, {170,132,80}, {222,206,150}};
        const u8 *base = c[h.block < 8 ? h.block : 1];
        float light = h.side == 1 ? 1.0f : h.side == 0 ? 0.75f : 0.62f;
        light *= 0.9f + rnd((int)(h.dist * d[0] * 4 + 999), (int)(h.dist * 4), y / 2) * 0.2f;
        for (int i = 0; i < 3; i++) col[i] = base[i] * light;
    }
    float t = d[1] < 0 ? (7 - o[1]) / d[1] : 1e9f; // lake surface is at height 7
    if (t < (h.block ? h.dist : 110)) {
        int wx = (int)(o[0] + d[0] * t), wz = (int)(o[2] + t);
        if (wx >= 0 && wx < W && wz >= 0 && wz < D && map[wx][6][wz] == WATER) { col[0] = 62; col[1] = 122; col[2] = 214; }
    }
    for (int i = 0; i < 3; i++) out[i] = col[i] > 255 ? 255 : (u8)col[i];
}
static C3D_Tex photo;
static void takePhoto(unsigned seed) {
    bw::generate(seed);
    u16 *tex = (u16 *)photo.data;
    for (int y = 0; y < 128; y++)
        for (int x = 0; x < 256; x++) {
            u8 c[3] = {0, 0, 0};
            if (x < 200 && y < 96) photoPixel(x, y, c);
            int m = (x & 1) | (y & 1) << 1 | (x & 2) << 1 | (y & 2) << 2 | (x & 4) << 2 | (y & 4) << 3;
            tex[((y >> 3) * 32 + (x >> 3)) * 64 + m] = (c[0] >> 3) << 11 | (c[1] >> 2) << 5 | c[2] >> 3;
        }
    C3D_TexFlush(&photo);
}

int main() {
    gfxInitDefault();
    C3D_Init(C3D_DEFAULT_CMDBUF_SIZE);
    C2D_Init(C2D_DEFAULT_MAX_OBJECTS * 2); // the pixel letters are many small squares
    C2D_Prepare();
    C3D_RenderTarget *top = C2D_CreateScreenTarget(GFX_TOP, GFX_LEFT);
    C3D_RenderTarget *bottom = C2D_CreateScreenTarget(GFX_BOTTOM, GFX_LEFT);
    buf = C2D_TextBufNew(512);
    mkdir("sdmc:/3ds", 0777);
    mkdir(GAME_DIR, 0777);
    mkdir(GAME_DIR "/mods", 0777);
    mkdir(GAME_DIR "/import", 0777);
    load();
    loadSkin();
    mkdir(GAME_DIR "/shaders", 0777);
    loadShaders();
    buildPanorama();
    C3D_TexInit(&photo, 256, 128, GPU_RGB565);
    C3D_TexSetFilter(&photo, GPU_NEAREST, GPU_NEAREST);
    startMusic();
    loadSettings();

    const u32 pink = RGB(255, 214, 220),
              dark = RGB(120, 85, 80), white = RGB(255, 255, 255), panel = RGB(50, 50, 55),
              row = RGB(75, 75, 80), green = RGB(40, 140, 30), grey = RGB(190, 190, 195);
    const char *menu[8] = {"Play", "Market", "Mods", "Help", "?", "Dressing Room", "Settings", "My Add-ons"};
    const int mx[8] = {40, 40, 40, 8, 96, 178, 40, 162}, my[8] = {8, 56, 104, 196, 196, 196, 152, 152},
              mw[8] = {240, 240, 240, 80, 34, 134, 118, 118}, mh[8] = {44, 44, 44, 36, 36, 36, 40, 40};
    bool inWorlds = false;
    int sel = 0, cur = 0, tab = 0, frame = 0;
    const char *message = "";
    bool creating = false;
    char newName[25] = "My World";
    unsigned newSeed = 0;
    int newMode = 2, newDiff = 2, newTab = 0, newShader = 0;
    WorldPicks picks;                 // add-ons chosen for the new world
    std::vector<std::string> packs;   // add-ons on the SD card
    int pickPage = 0;
    const char *diffs[4] = {"Peaceful", "Easy", "Normal", "Hard"};

    while (aptMainLoop()) {
        hidScanInput();
        u32 down = hidKeysDown();
        touchPosition t = {};
        if (down & KEY_TOUCH) hidTouchRead(&t);
        bool touched = down & KEY_TOUCH;

        if (!inWorlds) {
            int pick = -1;
            if (down & (KEY_DOWN | KEY_RIGHT)) sel = (sel + 1) % 8;
            if (down & (KEY_UP | KEY_LEFT)) sel = (sel + 7) % 8;
            if (down & KEY_A) pick = sel;
            for (int i = 0; touched && i < 8; i++)
                if (hit(t, mx[i], my[i], mw[i], mh[i])) sel = pick = i;
            if (down & KEY_START) break;
            if (pick == 0) { inWorlds = true; tab = 0; message = ""; }
            if (pick == 1) { runMarket(top, bottom); message = ""; }
            if (pick == 2) { runModMaker(top, bottom); message = ""; }
            if (pick == 3) message = "Open Play, then tap a world";
            if (pick == 4) message = "Press START to quit";
            if (pick == 5) { runSkinEditor(top, bottom); message = ""; }
            if (pick == 6) { runSettings(top, bottom); message = ""; }
            if (pick == 7) { runAddonList(top, bottom); message = ""; }
        } else if (creating) {
            if ((down & KEY_B) || (touched && hit(t, 4, 4, 32, 28))) creating = false;
            if (down & KEY_R) newTab = (newTab + 1) % 3;
            if (down & KEY_L) newTab = (newTab + 2) % 3;
            for (int i = 0; touched && i < 3; i++)
                if (hit(t, 44 + i * 90, 4, 88, 28)) newTab = i;
            // rows: painted blocks, then each add-on, then each critter
            int rows = 1 + (int)packs.size() + bw::CRITTERS, pages = (rows + 3) / 4;
            if (newTab == 1) {
                if (touched && hit(t, 8, 168, 304, 28)) pickPage = (pickPage + 1) % pages;
                for (int i = 0; touched && i < 4; i++) {
                    int k = pickPage * 4 + i;
                    if (k >= rows || !hit(t, 8, 40 + i * 32, 304, 30)) continue;
                    if (!k) picks.painted = !picks.painted;
                    else if (k <= (int)packs.size()) {
                        auto found = std::find(picks.packs.begin(), picks.packs.end(), packs[k - 1]);
                        if (found != picks.packs.end()) picks.packs.erase(found);
                        else picks.packs.push_back(packs[k - 1]);
                    } else picks.critters ^= 1 << (k - 1 - (int)packs.size());
                }
            }
            if (newTab == 2)
                for (int i = 0; touched && i <= SHADERS; i++)
                    if (hit(t, 8 + (i % 4) * 77, 122 + (i / 4) * 33, 74, 31) && (!i || (owned & shaderBit(i - 1)))) newShader = i;
            if (newTab != 0) {
                down &= ~(KEY_X | KEY_Y | KEY_LEFT | KEY_RIGHT); // General tab controls
                if (!hit(t, 8, 200, 304, 36) && !hit(t, 4, 4, 32, 28)) touched = false;
            }
            if ((down & KEY_Y) || (touched && hit(t, 8, 50, 304, 30)))
                ask(newName, "World name", "Cancel", nullptr, "OK");
            if (down & KEY_X) newMode = 3 - newMode;
            if (touched && hit(t, 8, 98, 150, 30)) newMode = 2;
            if (touched && hit(t, 162, 98, 150, 30)) newMode = 1;
            if ((down & KEY_LEFT) && newDiff > 0) newDiff--;
            if ((down & KEY_RIGHT) && newDiff < 3) newDiff++;
            for (int i = 0; touched && i < 4; i++)
                if (hit(t, 8 + i * 77, 146, 73, 30)) newDiff = i;
            if (creating && ((down & KEY_A) || (touched && hit(t, 8, 200, 304, 36)))) {
                if (createWorld(newName, newMode, newDiff, picks, newShader, newSeed)) { cur = 0; message = "World created!"; }
                creating = false;
            }
        } else {
            int first = cur < 3 ? 0 : cur - 2;
            if ((down & KEY_B) || (touched && hit(t, 284, 4, 32, 28))) { inWorlds = false; message = ""; }
            for (int i = 0; touched && i < 1; i++)
                if (hit(t, 4 + i * 92, 4, 90, 28)) tab = i;
            if (inWorlds && tab == 0) {
                if ((down & KEY_DOWN) && cur + 1 < count) cur++;
                if ((down & KEY_UP) && cur > 0) cur--;
                int open = -1, edit = -1;
                bool create = (down & KEY_X) || (touched && hit(t, 8, 38, 304, 40));
                if (count && (down & KEY_A)) open = cur;
                if (count && (down & KEY_Y)) edit = cur;
                for (int i = 0; touched && i < 3 && first + i < count; i++) {
                    if (hit(t, 8, 84 + i * 46, 262, 44)) open = cur = first + i;
                    if (hit(t, 272, 84 + i * 46, 40, 44)) edit = cur = first + i;
                }
                if (create) {
                    if (count >= MAXW) message = "World list is full";
                    else { creating = true; strcpy(newName, "My World"); newMode = 2; newDiff = 2; newTab = 0; picks = WorldPicks(); packs = listPacks(); loadIcons(packs); pickPage = 0; newShader = shaderPick; message = "";
                          newSeed = (unsigned)osGetTime(); takePhoto(newSeed); }
                }
                else if (edit >= 0) { editWorld(edit); if (cur >= count && cur > 0) cur--; }
                else if (open >= 0) {
                    pauseMusic(true);
                    const World &w = worlds[open];
                    int marketPick = shaderPick;
                    useWorld(w.seed, w.noMods);
                    if (fullOn) { // your arm in the game takes the imported skin's color
                        const u8 *arm = fullSkin[18][2];
                        bw::handColor = C2D_Color32(arm[0], arm[1], arm[2], 255);
                    } else bw::handColor = 0xFF87AFE6;
                    if (w.shader == 1) shaderPick = 0;
                    else if (w.shader > 1 && (owned & shaderBit(w.shader - 2))) shaderPick = w.shader - 1;
                    runWorld(w.seed, w.mode, w.diff, top, bottom);
                    shaderPick = marketPick;
                    saveShop();
                    pauseMusic(false);
                }
            }
        }

        frame++;
        float bob = (frame / 30) % 2 ? 3 : 0;
        char s[64];

        C3D_FrameBegin(C3D_FRAME_SYNCDRAW);
        C2D_TargetClear(top, pink);
        C2D_SceneBegin(top);
        if (creating) { // photo of the world you are about to make
            static const Tex3DS_SubTexture sub = {200, 96, 0, 1, 200 / 256.0f, 1 - 96 / 128.0f};
            C2D_Image img = {&photo, &sub};
            rect(0, 0, 400, 240, RGB(50, 50, 55));
            text(newName, 200, 8, 0.7f, white, true);
            rect(6, 36, 388, 196, RGB(190, 190, 195));
            C2D_DrawImageAt(img, 8, 38, 0, nullptr, 1.92f, 2);
        } else {
            scene(frame);
            // title: soft shadow, plum outline, then cream fading to pink
            float ty = 20 + bob / 3;
            const u32 plum = RGB(110, 52, 72);
            pixelText("BLOCKWORLD", 203, ty + 5, 4, C2D_Color32(40, 15, 35, 120));
            for (int dx = -2; dx <= 2; dx += 4)
                for (int dy = -2; dy <= 2; dy += 4) pixelText("BLOCKWORLD", 200 + dx, ty + dy, 4, plum);
            pixelText("BLOCKWORLD", 200, ty, 4, RGB(255, 244, 222), RGB(255, 178, 204));
            blossom(50, ty - 8); blossom(340, ty + 24);
            pill(96, 59, 208, 17, C2D_Color32(110, 52, 72, 170)); // little ribbon under the title
            pixelText("Home is where you build it", 200, 64, 1, RGB(255, 236, 242));
            blossom(91, 62); blossom(299, 62);
            if (*message) {
                float wide = strlen(message) * 7 + 20;
                pill(200 - wide / 2, 210, wide, 19, C2D_Color32(110, 52, 72, 200));
                pixelText(message, 200, 216, 1, white);
            }
            pixelText("v0.3", 378, 226, 1, white);

        }
        C2D_TargetClear(bottom, inWorlds ? panel : RGB(64, 82, 62));
        C2D_SceneBegin(bottom);
        if (!inWorlds) {
            scene(frame, 40); // same view as the top screen (the bottom one is 40 px narrower on each side)
            for (int i = 0; i < 8; i++) {
                woodButton(mx[i], my[i], mw[i], mh[i], i == sel, menu[i], i > 5 ? 12 : 0);
                if (i < 3) menuIcon(i, mx[i] + 18, my[i] + mh[i] / 2 - 10);
                if (i > 5) menuIcon(i, mx[i] + 5, my[i] + mh[i] / 2 - 10);
            }
        } else if (creating) {
            button(4, 4, 32, 28, row, dark, "<");
            const char *heads[3] = {"General", "Add-ons", "Shader"};
            for (int i = 0; i < 3; i++) button(44 + i * 90, 4, 88, 28, newTab == i ? green : row, dark, heads[i]);
            if (newTab == 0) {
            text("World name", 8, 35, 0.45f, white);
            rect(8, 50, 304, 30, grey);
            rect(10, 52, 300, 26, RGB(30, 30, 34));
            text(newName, 18, 57, 0.55f, white);
            text("Game mode", 8, 83, 0.45f, white);
            button(8, 98, 150, 30, newMode == 2 ? green : grey, dark, "Survival", newMode == 2 ? white : dark);
            button(162, 98, 150, 30, newMode == 1 ? green : grey, dark, "Creative", newMode == 1 ? white : dark);
            text("Difficulty", 8, 131, 0.45f, white);
            for (int i = 0; i < 4; i++)
                button(8 + i * 77, 146, 73, 30, i == newDiff ? green : grey, dark, diffs[i], i == newDiff ? white : dark);
            text(newMode == 2 ? "Collect, craft and survive." : "Build freely with any block.", 160, 180, 0.45f, grey, true);
            } else if (newTab == 1) {
                int rows = 1 + (int)packs.size() + bw::CRITTERS, pages = (rows + 3) / 4;
                for (int i = 0; i < 4 && pickPage * 4 + i < rows; i++) {
                    int k = pickPage * 4 + i, c = k - 1 - (int)packs.size();
                    const char *name = !k ? "My painted blocks" : c < 0 ? packs[k - 1].c_str() : bw::critterNames[c];
                    bool on = !k ? picks.painted : c < 0 ? std::find(picks.packs.begin(), picks.packs.end(), packs[k - 1]) != picks.packs.end()
                                                         : (picks.critters >> c) & 1;
                    char label[48];
                    snprintf(label, sizeof(label), "%s: %s", name, on ? "On" : "Off");
                    button(8, 40 + i * 32, 304, 30, on ? green : grey, dark, label, on ? white : dark);
                    if (k && c < 0) { // the add-on's own icon, or its first letter if it has none
                        static const Tex3DS_SubTexture whole = {32, 32, 0, 1, 1, 0};
                        float y = 42 + i * 32;
                        if (icons[k - 1].ok) {
                            C2D_Image img = {&icons[k - 1].tex, &whole};
                            C2D_DrawImageAt(img, 11, y, 0, nullptr, 0.8125f, 0.8125f);
                        } else {
                            char first[2] = {(char)toupper((unsigned char)name[0]), 0};
                            rect(11, y, 26, 26, RGB(70, 90, 160));
                            text(first, 24, y + 5, 0.55f, white, true);
                        }
                    }
                }
                snprintf(s, sizeof(s), "More (%d/%d)", pickPage + 1, pages);
                button(8, 168, 304, 28, row, dark, s);
            } else {
                text("Shader", 8, 104, 0.45f, white);
                const char *packs[SHADERS + 1] = {"Off", "Aether"};
                for (int i = 0; i <= SHADERS; i++) {
                    bool have = !i || (owned & shaderBit(i - 1));
                    button(8 + (i % 4) * 77, 122 + (i / 4) * 33, 74, 31, i == newShader ? green : have ? grey : row, dark,
                           have ? packs[i] : "Locked", i == newShader || !have ? white : dark);
                }
                text("Buy the shader in the Market", 160, 186, 0.4f, grey, true);
            }
            button(8, 200, 304, 36, green, white, "CREATE");
        } else {
            snprintf(s, sizeof(s), "Worlds %d", count);
            const char *tabs[3] = {s, "Friends", "Servers"};
            for (int i = 0; i < 1; i++) button(4 + i * 92, 4, 90, 28, i == tab ? grey : row, dark, tabs[i]);
            button(284, 4, 32, 28, row, dark, "X");
            if (tab == 0) {
                button(8, 38, 304, 40, green, white, "Create New");
                int first = cur < 3 ? 0 : cur - 2;
                if (!count) text("No worlds yet. Tap Create New!", 160, 130, 0.55f, grey, true);
                for (int i = 0; i < 3 && first + i < count; i++) {
                    const World &w = worlds[first + i];
                    float y = 84 + i * 46;
                    rect(8, y, 262, 44, first + i == cur ? white : dark);
                    rect(10, y + 2, 258, 40, row);
                    rect(14, y + 6, 40, 12, RGB(120, 190, 255));   // little world picture
                    rect(14, y + 18, 40, 8, RGB(90, 170, 60));
                    rect(14, y + 26, 40, 12, RGB(130, 90, 60));
                    text(w.name, 62, y + 4, 0.52f, white);
                    text(w.mode == 2 ? "Survival" : "Creative", 62, y + 22, 0.45f, grey);
                    text(w.date, 210, y + 22, 0.45f, grey);
                    button(272, y, 40, 44, row, grey, "Edit");
                }
            } else {
                text(tab == 1 ? "Friends: not made yet" : "Servers: not made yet", 160, 120, 0.6f, grey, true);
            }
        }
        C3D_FrameEnd(0);
    }

    stopMusic();
    freeIcons();
    C3D_TexDelete(&pano);
    C3D_TexDelete(&photo);
    C2D_TextBufDelete(buf);
    C2D_Fini();
    C3D_Fini();
    gfxExit();
    return 0;
}
