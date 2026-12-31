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
#include "trendyskins.h"
#include "aethericon.h"
#include "shaderphotos.h"
#include "frutigerphotos.h"
#include "music.h"
#include "playcoins.h"
#include "diamonds.h"

#define GAME_DIR "sdmc:/3ds/BlockWorld3D"
#define MAXW 32
#define RGB(r, g, b) C2D_Color32(r, g, b, 255)

struct World { char name[25]; char date[12]; int mode; unsigned seed; int diff; int noMods; int shader; int sakura; }; // shader: 0 = Market choice, 1 = off, 2+ = pack
static World worlds[MAXW];
static int count = 0;
static C2D_TextBuf buf;

static void save() {
    FILE *f = fopen(GAME_DIR "/worlds.txt", "w");
    if (!f) return;
    for (int i = 0; i < count; i++)
        fprintf(f, "%d|%s|%u|%s\n", worlds[i].mode + (worlds[i].diff + 1) * 10 + worlds[i].noMods * 100 + worlds[i].shader * 1000 + worlds[i].sakura * 10000, worlds[i].date, worlds[i].seed, worlds[i].name);
    fclose(f);
}
static void load() {
    FILE *f = fopen(GAME_DIR "/worlds.txt", "r");
    if (!f) return;
    char line[96];
    while (count < MAXW && fgets(line, sizeof(line), f)) {
        World &w = worlds[count];
        if (sscanf(line, "%d|%11[^|]|%u|%24[^\n]", &w.mode, w.date, &w.seed, w.name) == 4) {
            w.shader = (w.mode / 1000) % 10;
            w.sakura = (w.mode / 10000) % 10; // 1 = sakura valley, 2 and up = Market worlds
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
    rect(x + 2, y + 2, w - 4, 2, C2D_Color32(255, 255, 255, 90));  // light top edge
    rect(x + 2, y + h - 5, w - 4, 3, C2D_Color32(0, 0, 0, 70));    // shaded bottom edge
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
    bool haveShader = false;
    for (int i = 0; i < SHADERS; i++) haveShader = haveShader || (owned & shaderBit(i));
    // with no shader bought there was nothing to choose, so follow the Market choice later
    w.shader = haveShader ? shader + 1 : 0;
    w.seed = seed; // the world shown in the photo
    w.sakura = 1;  // every new world is a sakura valley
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
static void fillPanorama() {
    u16 *tex = (u16 *)pano.data;
    for (int y = 0; y < PH; y++)
        for (int x = 0; x < PW; x++) { // 3DS textures are stored in 8x8 tiles in Z order
            int m = (x & 1) | (y & 1) << 1 | (x & 2) << 1 | (y & 2) << 2 | (x & 4) << 2 | (y & 4) << 3;
            tex[((y >> 3) * (PW >> 3) + (x >> 3)) * 64 + m] = cocoOn() ? coPano[(y < 120 ? y : 119) * 512 + x / 2] : panoPixel(x, y);
        }
    C3D_TexFlush(&pano);
}
static void buildPanorama() {
    buildLand();
    C3D_TexInit(&pano, PW, PH, GPU_RGB565);
    C3D_TexSetFilter(&pano, GPU_NEAREST, GPU_NEAREST);
    fillPanorama();
}
static void scene(int frame, float left = 0, bool petals = true) { // left: where this screen starts in the view
    static int was = -1; // repaint when Coconut is turned on or off
    if (was < 0) was = cocoOn();
    else if (was != cocoOn()) { was = cocoOn(); fillPanorama(); }
    static const Tex3DS_SubTexture sub = {PW, 120, 0, 1, 1, 1 - 120.0f / PH};
    C2D_Image img = {&pano, &sub};
    float x = -fmodf(frame * 0.7f, PW * 2.0f) - left;
    C2D_DrawImageAt(img, x, 0, 0, nullptr, 2, 2);
    C2D_DrawImageAt(img, x + PW * 2, 0, 0, nullptr, 2, 2); // wraps around
    for (int i = 0; petals && i < 22; i++) {                            // drifting petals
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
static void gem(float x, float y) { // little diamond, 11 x 9
    rect(x + 2, y, 7, 3, RGB(170, 245, 240));
    rect(x, y + 2, 11, 2, RGB(96, 208, 200));
    for (int i = 0; i < 5; i++) rect(x + 1 + i, y + 4 + i, 9 - 2 * i, 1, RGB(48, 160, 175));
}
// Skins: every skin in one list, sorted into categories, bought with diamonds
static void runSkins(C3D_RenderTarget *top, C3D_RenderTarget *bottom) {
    const int CATS = 2 + WINTER_PACKS + MYTH_PACKS, ROWS = 5, MYTHS = 1 + WINTER_PACKS, TRENDY = CATS - 1; // MYTHS = first myth category
    const char *outfitNames[4] = {"Gardener", "Cherry Red", "Night Blue", "Farmer"};
    int cat = TRENDY, sel = 0, frame = 0, shown = -1; // opens on the newest pack; // shown = which pack skin is in "look"
    static u8 look[32][16][4];
    const char *msg = "";
    char s[48];
    auto size = [&](int c) { return c == 0 ? 4 : c == TRENDY ? TRENDY_SKINS : 8; };
    auto title = [&](int c) { return c == 0 ? "Outfits" : c == TRENDY ? "Trendy Skins" : c < MYTHS ? winterPacks[c - 1] : mythPacks[c - MYTHS]; };
    // every skin has one number: 0-3 outfits, 4-83 winter, 84-139 myths, 140 and up trendy
    auto number = [&](int c, int i) { return c == 0 ? i : c == TRENDY ? 140 + i : c < MYTHS ? 4 + (c - 1) * 8 + i : 84 + (c - MYTHS) * 8 + i; };
    auto name = [&](int c, int i, char *out) {
        snprintf(out, 32, "%s", c == 0 ? outfitNames[i] : c == TRENDY ? trendyNames[i] : c < MYTHS ? winterNames[(c - 1) * 8 + i] : mythNames[(c - MYTHS) * 8 + i]);
    };
    // unpacks the PNG of a pack skin into fullSkin
    auto read = [&](int c, int i) { return c == TRENDY ? readTrendy(i) : c < MYTHS ? readWinter((c - 1) * 8 + i) : readMyth((c - MYTHS) * 8 + i); };
    // cover pictures for two packs
    static const Tex3DS_SubTexture coverPart = {COVER_W, COVER_H, 0, 1, COVER_W / 256.0f, 1 - COVER_H / 128.0f};
    const unsigned short *art[3] = {royalsCover, egyptCover, trendyCover};
    C3D_Tex cover[3];
    bool hasCover[3];
    for (int k = 0; k < 3; k++) {
        hasCover[k] = C3D_TexInit(&cover[k], 256, 128, GPU_RGB565);
        if (!hasCover[k]) continue;
        u16 *out = (u16 *)cover[k].data;
        for (int y = 0; y < COVER_H; y++)
            for (int x = 0; x < COVER_W; x++) out[texelAt(x, y, 256)] = art[k][y * COVER_W + x];
        C3D_TexFlush(&cover[k]);
    }
    // outfits are free; an Ice Kingdom pack bought before stays bought
    auto mine = [&](int c, int i) { return c == 0 || (c < MYTHS && (owned & ICE_OWNED)) || gems.owned[number(c, i)]; };
    while (aptMainLoop()) {
        hidScanInput();
        u32 down = hidKeysDown();
        touchPosition t = {};
        if (down & KEY_TOUCH) hidTouchRead(&t);
        bool touched = down & KEY_TOUCH;
        if ((down & (KEY_B | KEY_START)) || (touched && hit(t, 0, 0, 40, 28))) break;
        int turn = 0;
        if ((down & KEY_L) || (touched && hit(t, 0, 29, 44, 27))) turn = CATS - 1;
        if ((down & KEY_R) || (touched && hit(t, 276, 29, 44, 27))) turn = 1;
        if (turn) { cat = (cat + turn) % CATS; sel = 0; msg = ""; }
        int n = size(cat);
        if (down & KEY_UP) { sel = (sel + n - 1) % n; msg = ""; }
        if (down & KEY_DOWN) { sel = (sel + 1) % n; msg = ""; }
        int pages = (n + ROWS - 1) / ROWS, page = sel / ROWS, flip = 0;
        if ((down & KEY_LEFT) || (touched && hit(t, 0, 208, 76, 32))) flip = pages - 1;
        if ((down & KEY_RIGHT) || (touched && hit(t, 244, 208, 76, 32))) flip = 1;
        if (flip && pages > 1) { page = (page + flip) % pages; sel = page * ROWS; msg = ""; }
        for (int r = 0; touched && r < ROWS && page * ROWS + r < n; r++)
            if (hit(t, 8, 58 + r * 29, 304, 28)) { sel = page * ROWS + r; msg = ""; }

        if ((down & KEY_A) || (touched && hit(t, 80, 208, 160, 32))) {
            if (!mine(cat, sel)) {
                if (gems.diamonds < SKIN_PRICE) msg = "Not enough diamonds. Go mine!";
                else {
                    gems.diamonds -= SKIN_PRICE;
                    gems.owned[number(cat, sel)] = 1;
                    if (saveGems()) { playSfx(SFX_COIN); msg = "Bought! Press A to wear"; }
                    else { gems.diamonds += SKIN_PRICE; gems.owned[number(cat, sel)] = 0; msg = "Could not save"; }
                }
            } else if (cat) {
                msg = "Could not wear it";
                if (read(cat, sel)) {
                    fullOn = true;
                    msg = saveFullSkin() ? "Now wearing it!" : "Could not save";
                }
            } else {
                wearOutfit(sel);
                msg = "Could not save";
                if (FILE *f = fopen(SKIN_FILE, "wb")) {
                    fullOn = false; // this replaces an imported skin
                    if (fwrite(skin, sizeof(skin), 1, f) == 1 && saveFullSkin()) msg = "Now wearing it!";
                    fclose(f);
                }
            }
        }
        page = sel / ROWS;
        bool have = mine(cat, sel);
        if (cat && shown != number(cat, sel)) { // unpack the PNG only when the choice changes
            static u8 worn[32][16][4];
            memcpy(worn, fullSkin, sizeof(worn));
            if (!read(cat, sel)) memset(fullSkin, 0, sizeof(fullSkin));
            memcpy(look, fullSkin, sizeof(look));
            memcpy(fullSkin, worn, sizeof(worn));
            shown = number(cat, sel);
        }

        C3D_FrameBegin(C3D_FRAME_SYNCDRAW);
        frame++;
        C2D_TargetClear(top, PINK);
        C2D_SceneBegin(top);
        scene(frame);
        name(cat, sel, s);
        heading(s, 200, 14, 3);
        // frame only, so the menu panorama shows behind the skin
        rect(42, 44, 146, 4, PLUM); rect(42, 200, 146, 4, PLUM);
        rect(40, 46, 4, 156, PLUM); rect(186, 46, 4, 156, PLUM);
        pill(81, 191, 68, 8, C2D_Color32(40, 15, 35, 110)); // shadow under the feet
        if (cat) {
            for (int r = 0; r < 32; r++)
                for (int c = 0; c < 16; c++) {
                    const u8 *p = look[r][c];
                    if (p[3]) rect(83 + c * 4.5f, 52 + r * 4.5f, 4.5f, 4.5f, RGB(p[0], p[1], p[2]));
                }
        } else {
            u8 keep[3][64];
            memcpy(keep, skin, sizeof(skin));
            wearOutfit(sel);
            drawSkin(115, 52, 1.6f);
            memcpy(skin, keep, sizeof(skin));
        }
        card(214, 44, 146, 160, GOLD);
        int art_ = cat == TRENDY ? 2 : cat == WINTER_PACKS ? 0 : !strcmp(title(cat), "Egyptian Myths") ? 1 : -1;
        if (art_ >= 0 && hasCover[art_]) { // cover picture on top, price under it
            C2D_Image img = {&cover[art_], &coverPart};
            C2D_DrawImageAt(img, 216, 48, 0);
        } else {
            const char *full = title(cat), *gap = strlen(full) > 19 ? strchr(full + 10, ' ') : nullptr;
            if (gap) { // long pack names take two lines
                snprintf(s, sizeof(s), "%.*s", (int)(gap - full), full);
                pixelText(s, 287, 56, 1, PLUM);
                pixelText(gap + 1, 287, 68, 1, PLUM);
            } else pixelText(full, 287, 56, 1, PLUM);
        }
        if (have) tag(259, 148, 56, cat == 0 ? "Free" : "Owned", LEAFGREEN);
        else {
            tag(251, 132, 72, "-30% SALE", RGB(220, 40, 60));
            gem(258, 158);
            snprintf(s, sizeof(s), "%d", SKIN_PRICE);
            pixelText(s, 292, 152, 3, PLUM);
            snprintf(s, sizeof(s), "%d", SKIN_WAS);
            pixelText(s, 330, 158, 1, RGB(160, 100, 120));
            rect(322, 161, 16, 1, RGB(220, 40, 60)); // crossed out
            pixelText("Mine stone to", 287, 180, 1, PLUM);
            pixelText("find diamonds", 287, 191, 1, PLUM);
        }
        note(msg, 200, 214);

        C2D_TargetClear(bottom, PINK);
        C2D_SceneBegin(bottom);
        scene(frame, 40);
        woodButton(4, 4, 30, 22, false, "<");
        heading("SKINS", 134, 8, 2);
        card(232, 3, 84, 24, PLUM);
        gem(241, 11);
        snprintf(s, sizeof(s), "%d", gems.diamonds);
        text(s, 258, 7, 0.5f, PLUM);
        woodButton(8, 31, 32, 22, false, "<");
        woodButton(280, 31, 32, 22, false, ">");
        note(title(cat), 160, 33);
        for (int r = 0; r < ROWS && page * ROWS + r < n; r++) {
            int i = page * ROWS + r;
            float y = 58 + r * 29;
            card(8, y, 304, 27, sel == i ? GOLD : PLUM);
            name(cat, i, s);
            pixelText(s, 18 + (strlen(s) * 7 - 2) / 2.0f, y + 10, 1, PLUM);
            if (mine(cat, i)) tag(248, y + 6, 56, cat == 0 ? "Free" : "Owned", LEAFGREEN);
            else {
                tag(196, y + 6, 40, "-30%", RGB(220, 40, 60));
                gem(262, y + 9);
                snprintf(s, sizeof(s), "%d", SKIN_PRICE);
                pixelText(s, 288, y + 10, 1, PLUM);
            }
        }
        woodButton(8, 212, 62, 24, false, "<<");
        woodButton(250, 212, 62, 24, false, ">>");
        woodButton(80, 212, 160, 24, true, have ? "Wear (A)" : "Buy (A)");
        C3D_FrameEnd(0);
    }
    C3D_FrameBegin(C3D_FRAME_SYNCDRAW); // wait for the GPU before freeing
    C3D_FrameEnd(0);
    for (int k = 0; k < 3; k++)
        if (hasCover[k]) C3D_TexDelete(&cover[k]);
}
// ---- Dressing Room: a line-up of your looks on top, the buttons below ----
typedef u8 Look[32][16][4];
static void dressFigure(const Look &look, float cx, float y, float px) {
    for (int r = 0; r < 32; r++)
        for (int c = 0; c < 16; c++) {
            const u8 *p = look[r][c];
            if (p[3]) rect(cx + (c - 8) * px, y + r * px, px, px, RGB(p[0], p[1], p[2]));
        }
}
static void dressHeader(float w, const char *left, int diamonds) {
    char s[16];
    rect(0, 0, w, 26, CREAM);
    rect(0, 26, w, 2, RGB(122, 74, 48));
    pixelText(left, 10 + (strlen(left) * 7 - 2) / 2.0f, 10, 1, PLUM);
    pill(w - 66, 5, 60, 16, PLUM);
    gem(w - 60, 9);
    snprintf(s, sizeof(s), "%d", diamonds);
    pixelText(s, w - 28, 10, 1, GOLD);
}
// shown[0..3]: two on the left, the picked one, one on the right
static void dressTop(const Look *shown, const char *name, int diamonds) {
    dressHeader(400, "Dressing Room", diamonds);
    const float cx[4] = {40, 100, 222, 344};
    for (int i = 0; i < 4; i++) {
        float px = i == 2 ? 4.5f : 3, y = i == 2 ? 42 : 72;
        pill(cx[i] - 6 * px, y + 32 * px - 3, 12 * px, 7, C2D_Color32(20, 10, 20, 120));
        dressFigure(shown[i], cx[i], y, px);
    }
    woodButton(146, 96, 26, 28, false, "<");
    woodButton(272, 96, 26, 28, false, ">");
    note(name, 200, 204);
}
static void dressBottom(const Look *featured, const char *label, bool current, const char *msg, int diamonds) {
    dressHeader(320, "< Back", diamonds);
    const char *rail[3] = {"Skins", "Paint", "Import"};
    for (int i = 0; i < 3; i++) woodButton(4, 34 + i * 34, 60, 28, false, rail[i]);
    woodButton(72, 34, 30, 28, false, "<");
    woodButton(286, 34, 30, 28, false, ">");
    pill(106, 34, 176, 28, RGB(20, 12, 20));
    pixelText(label, 194, 45, 1, CREAM);
    woodButton(72, 68, 168, 32, true, current ? "Edit Character" : "Wear this");
    woodButton(244, 68, 34, 32, false, "Del");
    woodButton(282, 68, 34, 32, false, "?");
    note(msg, 193, 106);
    rect(0, 134, 320, 106, RGB(122, 74, 48));
    rect(3, 137, 314, 100, RGB(62, 44, 52));
    pixelText("Featured skins", 60, 143, 1, CREAM);
    for (int i = 0; i < 5; i++) {
        float x = 8 + i * 62;
        card(x, 156, 56, 76, PLUM);
        dressFigure(featured[i], x + 28, 162, 2);
    }
}
// look number: -1 = what you wear now, 0-3 outfits, 4 and up pack skins
static void dressLook(int n, Look out) {
    if (n < 0) { frontView(out); return; }
    static Look keepFull;
    memcpy(keepFull, fullSkin, sizeof(keepFull));
    bool keepOn = fullOn;
    if (n < 4) {
        u8 keep[3][64];
        memcpy(keep, skin, sizeof(skin));
        wearOutfit(n);
        fullOn = false;
        frontView(out);
        memcpy(skin, keep, sizeof(skin));
    } else {
        int k = n - 4, winter = WINTER_PACKS * 8;
        if (!(n >= 140 ? readTrendy(n - 140) : k < winter ? readWinter(k) : readMyth(k - winter))) memset(fullSkin, 0, sizeof(fullSkin));
        memcpy(out, fullSkin, sizeof(Look));
    }
    memcpy(fullSkin, keepFull, sizeof(keepFull));
    fullOn = keepOn;
}
static bool saveWorn() { // keeps what you have on
    FILE *f = fopen(SKIN_FILE, "wb");
    if (!f) return false;
    bool ok = fwrite(skin, sizeof(skin), 1, f) == 1;
    ok = !fclose(f) && ok;
    return saveFullSkin() && ok;
}
static void runDressing(C3D_RenderTarget *top, C3D_RenderTarget *bottom) {
    const char *outfitNames[4] = {"Gardener", "Cherry Red", "Night Blue", "Farmer"};
    static Look shown[4], featured[5];
    int list[1 + SHOP_SKINS], count = 0, sel = 0, frame = 0;
    bool stale = true, again = true; // redo the list, redraw the looks
    const char *msg = "";
    bool sure = false; // Del needs a second tap
    loadSkin();
    for (int i = 0; i < 5; i++) dressLook(4 + i * 8, featured[i]);
    while (aptMainLoop()) {
        if (stale) { // your look, the outfits, then the skins you own
            count = 0;
            list[count++] = -1;
            for (int n = 0; n < SHOP_SKINS; n++)
                if (n < 4 || gems.owned[n] || (n < 4 + WINTER_PACKS * 8 && (owned & ICE_OWNED))) list[count++] = n;
            sel %= count;
            stale = false;
            again = true;
        }
        if (again) {
            for (int i = 0; i < 4; i++) dressLook(list[(sel + i - 2 + count) % count], shown[i]);
            again = false;
        }
        hidScanInput();
        u32 down = hidKeysDown();
        touchPosition t = {};
        if (down & KEY_TOUCH) hidTouchRead(&t);
        bool touched = down & KEY_TOUCH;
        if ((down & (KEY_B | KEY_START)) || (touched && hit(t, 0, 0, 60, 28))) break;
        int turn = 0;
        if ((down & (KEY_LEFT | KEY_L)) || (touched && hit(t, 72, 34, 30, 28))) turn = count - 1;
        if ((down & (KEY_RIGHT | KEY_R)) || (touched && hit(t, 286, 34, 30, 28))) turn = 1;
        if (turn) { sel = (sel + turn) % count; again = true; msg = ""; sure = false; }
        int n = list[sel];
        if ((down & KEY_A) || (touched && hit(t, 72, 68, 168, 32))) {
            sure = false;
            if (n < 0) { runSkinEditor(top, bottom); stale = true; continue; }
            if (n < 4) { wearOutfit(n); fullOn = false; }
            else { static Look pick; dressLook(n, pick); memcpy(fullSkin, pick, sizeof(pick)); fullOn = true; }
            msg = saveWorn() ? "Now wearing it!" : "Could not save";
            sel = 0;
            again = true;
        }
        if (touched && hit(t, 244, 68, 34, 32)) {
            if (!sure) { sure = true; msg = "Tap Del again to reset"; }
            else {
                defaultSkin();
                fullOn = false;
                msg = saveWorn() ? "Back to the plain skin" : "Could not save";
                sure = false;
                sel = 0;
                again = true;
            }
        }
        if (touched && hit(t, 282, 68, 34, 32)) msg = "Arrows: pick  A: wear";
        if (touched && hit(t, 4, 68, 60, 28)) { runSkinEditor(top, bottom); stale = true; continue; }
        if (touched && hit(t, 4, 102, 60, 28)) {
            msg = importSkin();
            if (fullOn && !strncmp(msg, "Imported", 8)) msg = saveWorn() ? "Imported and saved!" : "Could not save";
            sel = 0;
            again = true;
        }
        if (touched && (hit(t, 4, 34, 60, 28) || hit(t, 0, 156, 320, 80))) { // the skin shop
            runSkins(top, bottom);
            loadSkin();
            stale = true;
            continue;
        }
        n = list[sel];
        char name[32];
        if (n < 0) strcpy(name, "This is your character");
        else if (n < 4) strcpy(name, outfitNames[n]);
        else if (n >= 140) snprintf(name, sizeof(name), "%s", trendyNames[n - 140]);
        else if (n < 4 + WINTER_PACKS * 8) snprintf(name, sizeof(name), "%s", winterNames[n - 4]);
        else snprintf(name, sizeof(name), "%s", mythNames[n - 4 - WINTER_PACKS * 8]);

        C3D_FrameBegin(C3D_FRAME_SYNCDRAW);
        frame++;
        C2D_TargetClear(top, PINK);
        C2D_SceneBegin(top);
        scene(frame);
        dressTop(shown, name, gems.diamonds);
        C2D_TargetClear(bottom, PINK);
        C2D_SceneBegin(bottom);
        scene(frame, 40);
        dressBottom(featured, n < 0 ? "Current look" : name, n < 0, msg, gems.diamonds);
        C3D_FrameEnd(0);
    }
}

#include "cutepc.h"
#include "addonshop.h"
// side menu icons, 12 x 12 pixel art drawn twice as big
static void marketIcon(int which, float x, float y) {
    static const char *art[5][12] = {
        {"dddddddddddd", "dbbbbbbbbbbd", "dbbbbbbyybbd", "dbbbbbyyyybd", "dbbbbbyyyybd", "dbbbbbbyybbd", "dbbggbbbbbbd", "dbggggbbbggd", "dggggggbgggd", "dGGGGgggggGd", "dGGGGGGGGGGd", "dddddddddddd"},
        {"...hhhhhh...", "..hhhhhhhh..", "..hssssssh..", "..sdssssds..", "..srssssrs..", "...ssssss...", ".pppppppppp.", ".spppppppps.", ".s.pppppp.s.", "...nnnnnn...", "...nn..nn...", "...dd..dd..."},
        {"............", "..CC....CC..", ".CccC..CccC.", ".CccccccccC.", "CccccccccccC", "CcwdccccwdcC", "CcddccccddcC", "CrrccddccrrC", "CccccccccccC", ".CccccccccC.", "..CCCCCCCC..", "............"},
        {"dddddddddddd", "dCCCCCCCCCCd", "dCwwccccccCd", "dCwcccccccCd", "dCccccccccCd", "dCccccccccCd", "dCCCCCCCCCCd", "dddddddddddd", ".....dd.....", "....dddd....", ".dddddddddd.", ".dwdwdwdwdd."},
        {"....OOOO....", "..OOooooOO..", ".OooookkooO.", ".OokkokkooO.", "OookkoooooOO", "OoooooookkOO", "OoooooooooOO", "OokkooooooOO", ".OokkookkoO.", ".OoooookkOO.", "..OOooooOO..", "....OOOO...."},
    };
    for (int r = 0; r < 12; r++)
        for (int c = 0; c < 12; c++) {
            u32 color;
            switch (art[which][r][c]) {
                case 'd': color = RGB(70, 40, 70); break;
                case 'b': color = RGB(120, 190, 255); break;
                case 'y': color = RGB(255, 214, 60); break;
                case 'g': color = RGB(90, 170, 60); break;
                case 'G': color = RGB(55, 120, 45); break;
                case 'h': color = RGB(95, 60, 45); break;
                case 's': color = RGB(248, 204, 164); break;
                case 'p': color = RGB(235, 120, 160); break;
                case 'n': color = RGB(65, 60, 160); break;
                case 'w': color = RGB(255, 255, 255); break;
                case 'c': color = RGB(80, 190, 235); break;
                case 'C': color = RGB(45, 130, 200); break;
                case 'o': color = RGB(240, 185, 90); break;
                case 'O': color = RGB(185, 120, 50); break;
                case 'k': color = RGB(110, 65, 40); break;
                case 'r': color = RGB(245, 140, 150); break;
                default: continue; // see-through
            }
            rect(x + c * 2, y + r * 2, 2, 2, color);
        }
}
static void runAddonList(C3D_RenderTarget *top, C3D_RenderTarget *bottom);
// shop card pictures, 16 x 13 pixels: cat, pickaxe over a block, gift box
static const char *cardArt[3][13] = {
    {"..kk........kk..", ".kopk......kpok.", ".koopkkkkkkpook.", "kooooooooooooook", "kooooooooooooook", "koowkoooooowkook", "kookkoooooookkok",
     "kooooooppooooook", "kppoowwkkwwooppk", "koooowwwwwwooook", ".koooowwwwooook.", "..kkoooooooookk.", "....kkkkkkkkk..."},
    {"....kkkkkkk.....", "..kkcccccccck...", ".kcckkkkkkbwk...", ".kk......kbbkk..", "........kbbk....", "..kkkkkkbbkkkk..", "..kggggbbgggGk..",
     "..kgggbbgggGGk..", "..kddbbddddddk..", "..kdbbddddddDk..", "..kbbddddddDDk..", "..kddddddDDDDk..", "..kkkkkkkkkkkk.."},
    {"....kk....kk....", "...kyyk..kyyk...", "...kykyk.ykyk...", "....kkyyyykk....", ".kkkkkkyykkkkkk.", ".krrrrryyrrrrrk.", ".kkkkkkyykkkkkk.",
     "..krrrryyrrrRk..", "..krrrryyrrrRk..", "..krrrryyrrrRk..", "..krrrryyrrrRk..", "..kRRRRYYRRRRk..", "..kkkkkkkkkkkk.."}};
static u32 cardColor(char c) {
    switch (c) {
        case 'k': return RGB(52, 30, 36);    case 'o': return RGB(236, 154, 72);  case 'p': return RGB(244, 150, 160);
        case 'w': return RGB(255, 246, 232); case 'c': return RGB(120, 220, 214); case 'b': return RGB(150, 98, 56);
        case 'g': return RGB(120, 190, 80);  case 'G': return RGB(78, 146, 60);   case 'd': return RGB(166, 112, 72);
        case 'D': return RGB(124, 80, 54);   case 'y': return RGB(255, 214, 80);  case 'Y': return RGB(206, 160, 50);
        case 'r': return RGB(214, 72, 84);   default: return RGB(166, 46, 64);
    }
}
// three of the game's own outfits, head and shoulders
static void cardSkins(float cx, float bottom, float px) {
    const int which[3] = {0, 1, 3};
    for (int n = 0; n < 3; n++)
        for (int r = 0; r < 13; r++)
            for (int c = 0; c < 8; c++) {
                char ch = outfits[which[n]][r < 8 ? 0 : 1][(r < 8 ? r : r - 8) * 8 + c];
                int k = ch >= 'a' ? ch - 'a' + 10 : ch - '0';
                rect(cx + ((n - 1) * 10 - 4 + c) * px, bottom - (13 - r) * px, px, px, RGB(skinPal[k][0], skinPal[k][1], skinPal[k][2]));
            }
}
// real pictures for the shop cards, one 256 x 128 texture each
struct CardPic { C3D_Tex tex; int w, h; bool ok, top; };
static u16 to565(int r, int g, int b) { return (u16)((r >> 3) << 11 | (g >> 2) << 5 | b >> 3); }
// copies a w x h picture into the card texture, shrinking it if it is too big
template <class Pixel> static void makeCardPic(CardPic &p, int w, int h, Pixel pixel, bool smooth = true) {
    p.ok = C3D_TexInit(&p.tex, 256, 128, GPU_RGB565);
    p.top = false;
    if (!p.ok) return;
    p.w = w > 256 ? 256 : w;
    p.h = h > 128 ? 128 : h;
    u16 *out = (u16 *)p.tex.data;
    for (int y = 0; y < p.h; y++)
        for (int x = 0; x < p.w; x++) out[texelAt(x, y, 256)] = pixel(x * w / p.w, y * h / p.h);
    if (smooth) C3D_TexSetFilter(&p.tex, GPU_LINEAR, GPU_LINEAR);
    C3D_TexFlush(&p.tex);
}
// fills the box with the middle of the picture, without stretching it
static void drawCardPic(CardPic &p, float x, float y, float w, float h) {
    float cw = p.w, ch = p.h;
    if (cw / ch > w / h) cw = ch * w / h;
    else ch = cw * h / w;
    float left = p.top ? 0 : (p.w - cw) / 2, up = p.top ? 0 : (p.h - ch) / 2;
    Tex3DS_SubTexture part = {(u16)w, (u16)h, left / 256, 1 - up / 128, (left + cw) / 256, 1 - (up + ch) / 128};
    C2D_Image img = {&p.tex, &part};
    C2D_DrawImageAt(img, x, y, 0);
}
// three skins from the packs, whole body, twice their size
static void makeSkinsPic(CardPic &p) {
    static u8 keep[32][16][4], look[3][32][16][4];
    memcpy(keep, fullSkin, sizeof(keep)); // reading a pack skin writes over the worn one
    bool wasOn = fullOn;
    bool got[3] = {readWinter(0), false, false};
    memcpy(look[0], fullSkin, sizeof(keep));
    got[1] = readMyth(0);
    memcpy(look[1], fullSkin, sizeof(keep));
    got[2] = readMyth(1);
    memcpy(look[2], fullSkin, sizeof(keep));
    memcpy(fullSkin, keep, sizeof(keep));
    fullOn = wasOn;
    makeCardPic(p, 106, 67, [&](int x, int y) {
        for (int n = 0; n < 3; n++) {
            int sx = x - (2 + n * 35), sy = y - 2;
            if (got[n] && sx >= 0 && sx < 32 && sy >= 0 && sy < 64 && look[n][sy / 2][sx / 2][3] > 127) {
                const u8 *c = look[n][sy / 2][sx / 2];
                return to565(c[0], c[1], c[2]);
            }
        }
        return to565(116, 90, 160);
    }, false);
}
// Worlds: bought once with diamonds, then each download adds a new one to your world list
static void runWorldShop(C3D_RenderTarget *top, C3D_RenderTarget *bottom) {
    const char *names[3] = {"One Block", "Sky Islands", "Lost Island"};
    const char *about[3] = {"One block that keeps coming back", "Little islands high in the sky", "A tiny island in a wide sea"};
    const int cost[3] = {5, 8, 8};
    const char *msg = "Tap a world, then press A";
    int sel = 0, have = 0;
    if (FILE *f = fopen(GAME_DIR "/worldshop.txt", "r")) {
        if (fscanf(f, "%d", &have) != 1) have = 0;
        fclose(f);
    }
    char s[48];
    while (aptMainLoop()) {
        hidScanInput();
        u32 down = hidKeysDown();
        touchPosition t = {};
        if (down & KEY_TOUCH) hidTouchRead(&t);
        bool touched = down & KEY_TOUCH, take = down & KEY_A;
        if ((down & (KEY_B | KEY_START)) || (touched && hit(t, 0, 0, 80, 24))) break;
        if (down & KEY_UP) sel = (sel + 2) % 3;
        if (down & KEY_DOWN) sel = (sel + 1) % 3;
        for (int i = 0; touched && i < 3; i++)
            if (hit(t, 8, 30 + i * 52, 304, 48)) sel = i;
        if (touched && hit(t, 60, 192, 200, 40)) take = true;
        if (take) {
            if (count >= MAXW) msg = "World list is full";
            else if (!(have & 1 << sel) && gems.diamonds < cost[sel]) msg = "Not enough diamonds. Go mine!";
            else {
                if (!(have & 1 << sel)) {
                    gems.diamonds -= cost[sel];
                    saveGems();
                    have |= 1 << sel;
                    if (FILE *f = fopen(GAME_DIR "/worldshop.txt", "w")) { fprintf(f, "%d\n", have); fclose(f); }
                }
                createWorld(names[sel], 2, 2, WorldPicks(), 0, (unsigned)osGetTime());
                worlds[0].sakura = sel + 2; // which kind of world it is
                save();
                playSfx(SFX_COIN);
                msg = "Downloaded! It's in your worlds";
            }
        }
        C3D_FrameBegin(C3D_FRAME_SYNCDRAW);
        C2D_TargetClear(top, RGB(130, 180, 240));
        C2D_SceneBegin(top);
        auto block = [&](float x, float y, float z, u32 cap) { rect(x, y, z, z, RGB(130, 90, 55)); rect(x, y, z, z / 4, cap); };
        const u32 grass = RGB(100, 180, 65), sand = RGB(225, 205, 145);
        if (sel == 0) block(176, 90, 48, grass);
        else if (sel == 1) {
            for (int i = 0; i < 5; i++) block(70 + i * 24, 130, 24, grass);
            for (int i = 0; i < 3; i++) block(270 + i * 20, 100, 20, sand);
        } else {
            rect(0, 150, 400, 90, RGB(50, 110, 210));
            for (int i = 0; i < 6; i++) block(128 + i * 24, 132, 24, i == 0 || i == 5 ? sand : grass);
        }
        if (sel) { // a tree
            const float x = sel == 1 ? 118 : 188, y = sel == 1 ? 130 : 132;
            rect(x + 6, y - 40, 12, 40, RGB(105, 75, 45));
            rect(x - 18, y - 68, 60, 34, RGB(60, 135, 55));
        }
        text(names[sel], 200, 16, 0.8f, RGB(255, 255, 255), true);
        text(about[sel], 200, 214, 0.5f, RGB(255, 255, 255), true);
        C2D_TargetClear(bottom, RGB(30, 32, 34));
        C2D_SceneBegin(bottom);
        rect(0, 0, 320, 24, RGB(198, 198, 198));
        text("<  Worlds", 8, 4, 0.5f, RGB(50, 50, 52));
        snprintf(s, sizeof(s), "%d diamonds", gems.diamonds);
        text(s, 236, 5, 0.45f, RGB(30, 90, 120));
        for (int i = 0; i < 3; i++) {
            const int y = 30 + i * 52;
            if (i == sel) rect(6, y - 2, 308, 52, RGB(255, 255, 255));
            rect(8, y, 304, 48, RGB(74, 74, 76));
            text(names[i], 18, y + 8, 0.55f, RGB(255, 255, 255));
            if (have & 1 << i) strcpy(s, "Owned");
            else snprintf(s, sizeof(s), "%d diamonds", cost[i]);
            text(s, 18, y + 28, 0.4f, RGB(255, 214, 60));
        }
        rect(60, 192, 200, 28, RGB(70, 170, 70));
        text(have & 1 << sel ? "Download (A)" : "Buy and download (A)", 160, 198, 0.45f, RGB(255, 255, 255), true);
        text(msg, 160, 224, 0.4f, RGB(255, 255, 255), true);
        C3D_FrameEnd(0);
    }
}
// store layout: top bar, side rail, 5 category buttons, then two rows of 4 cards
static void runMarket(C3D_RenderTarget *top, C3D_RenderTarget *bottom) {
    const int ADDONS = 11, ITEMS = ADDONS + SHADERS, PER = 4; // items: add-ons first, then shaders
    const char *names[ITEMS] = {"Biscuits", "Tato Cat", "Limb Pop", "Punch Cat", "Smiley", "Family", "Mob News", "Guns 2", "Shadow", "Katana", "Summer", "Aether", "Clear Day", "Frutiger"};
    const int price[SHADERS] = {300, 200, 250};
    const int start[2] = {0, ADDONS}, len[2] = {ADDONS, SHADERS};
    const u32 bar = RGB(198, 198, 198), dark = RGB(30, 32, 34), box = RGB(74, 74, 76), white = RGB(255, 255, 255), gold = RGB(255, 214, 60), ink = RGB(50, 50, 52), green = RGB(70, 170, 70), blue = RGB(50, 110, 220);
    const char *msg = "Tap a card to open it";
    int row = 0, col = 0, page[2] = {0, 0}, photo = 0, loaded = -1;
    char s[48];
    C3D_Tex photoTex;
    bool hasPhoto = C3D_TexInit(&photoTex, 512, 256, GPU_RGB565);
    static const Tex3DS_SubTexture photoPart = {PHOTO_W, PHOTO_H, 0, 1, PHOTO_W / 512.0f, 1 - PHOTO_H / 256.0f};
    static CardPic pics[SHADERS];
    makeCardPic(pics[0], PHOTO_W, PHOTO_H, [](int x, int y) { return (u16)photos[0][y * PHOTO_W + x]; });
    makeCardPic(pics[1], PHOTO_W, PHOTO_H, [](int x, int y) { return (u16)photos[1][y * PHOTO_W + x]; });
    makeCardPic(pics[2], 262, 147, [](int x, int y) { return (u16)aeroPhotos[0][y * 262 + x]; });
    pics[0].top = true;
    auto bevel = [&](float x, float y, float w, float h, u32 fill) { // raised button
        rect(x, y, w, h, dark);
        rect(x + 1, y + 1, w - 2, h - 2, RGB(235, 235, 235));
        rect(x + 3, y + 3, w - 4, h - 4, RGB(110, 110, 112));
        rect(x + 3, y + 3, w - 6, h - 6, fill);
    };
    while (aptMainLoop()) {
        hidScanInput();
        u32 down = hidKeysDown();
        touchPosition t = {};
        if (down & KEY_TOUCH) hidTouchRead(&t);
        bool touched = down & KEY_TOUCH;
        if ((down & (KEY_B | KEY_START)) || (touched && hit(t, 0, 0, 40, 24))) break;
        if ((down & KEY_X) || (touched && hit(t, 204, 26, 55, 30))) { runAddonList(top, bottom); continue; }
        if (touched && hit(t, 261, 26, 55, 30)) { runWorldShop(top, bottom); continue; }
        if (touched && (hit(t, 33, 26, 55, 30) || hit(t, 0, 56, 30, 30))) { runSkins(top, bottom); continue; }
        if (touched && (hit(t, 90, 26, 55, 30) || hit(t, 0, 88, 30, 30))) { runModShop(top, bottom); continue; }
        if (touched && (hit(t, 147, 26, 55, 30) || hit(t, 0, 120, 30, 30))) { runAddonShop(top, bottom); continue; }
        if (down & (KEY_UP | KEY_DOWN)) row = 1 - row;
        if (down & KEY_RIGHT) col = (page[row] * PER + col % PER + 1) % len[row];
        else if (down & KEY_LEFT) col = (page[row] * PER + col % PER + len[row] - 1) % len[row];
        else col = page[row] * PER + col % PER;
        if (col >= len[row]) col = len[row] - 1;
        page[row] = col / PER;
        int open = (down & KEY_A) ? start[row] + col : -1;
        for (int r = 0; touched && r < 2; r++) {
            const int y = 70 + r * 94, pages = (len[r] + PER - 1) / PER;
            const bool back = hit(t, 31, y, 14, 76), next = hit(t, 305, y, 14, 76);
            if (back || next) { page[r] = (page[r] + (next ? 1 : pages - 1)) % pages; row = r; col = page[r] * PER; }
            for (int k = 0; k < PER && page[r] * PER + k < len[r]; k++)
                if (hit(t, 46 + k * 65, y, 63, 76)) { row = r; col = page[r] * PER + k; open = start[r] + col; }
        }
        int sel = start[row] + col;
        if (open >= 0 && open < ADDONS) {
            if (open == 0) runBiscuitShop(top, bottom);
            else if (open == 1) runCatShop(top, bottom);
            else if (open == 3) runPunchShop(top, bottom);
            else if (open == 5) runFamilyShop(top, bottom);
            else if (open == 7) runGunShop(top, bottom);
            else if (open == 8) runShadowShop(top, bottom);
            else if (open == 9) runKatanaShop(top, bottom);
            else if (open == 10) runCuteShop(top, bottom);
            else runAddonShop(top, bottom); // free ones and Mob News are handled there
            continue;
        }
        if (open >= ADDONS) {
            const int i = open - ADDONS;
            if (!(owned & shaderBit(i))) {
                int left = playCoins(price[i]);
                if (left < 0) {
                    const int have = playCoins(0);
                    msg = have < 0 ? "Could not read Play Coins" : have < price[i] ? "Not enough Play Coins. Go walk!" : "Could not pay";
                } else {
                    owned |= shaderBit(i);
                    shaderPick = i + 1;
                    playSfx(SFX_COIN);
                    msg = "Bought! Open a world";
                    saveShop();
                }
            } else {
                shaderPick = shaderPick == i + 1 ? 0 : i + 1;
                msg = shaderPick ? "Shader on" : "Shader off";
                saveShop();
            }
        }
        const int wallet = playCoins(0); // -1 if they cannot be read
        if (wallet < 0) strcpy(s, "--");
        else snprintf(s, sizeof(s), "%d", wallet);

        C3D_FrameBegin(C3D_FRAME_SYNCDRAW);
        C2D_TargetClear(top, dark);
        C2D_SceneBegin(top);
        const int shader = sel - ADDONS; // negative for an add-on
        if (shader >= 0) {
            const int count = shader == 2 ? AERO_PHOTOS : PHOTOS;
            if (down & KEY_R) photo++;
            if (down & KEY_L) photo += count - 1;
            photo %= count;
            const int key = (shader == 2) * 10 + photo;
            if (hasPhoto && loaded != key) {
                if (shader == 2) loadAeroPhoto(&photoTex, photo);
                else loadPhoto(&photoTex, photo);
                loaded = key;
            }
            if (shader != 1 && hasPhoto) {
                C2D_Image img = {&photoTex, &photoPart};
                C2D_DrawImageAt(img, 8, 34, 0, nullptr, 240.0f / PHOTO_W, 150.0f / PHOTO_H);
            } else landscape(8, 34, 240, 150, shaderPacks[shader]);
        } else addonTile(sel >= 9 ? sel + 1 : sel, 53, 34, 150, dark);
        rect(0, 0, 400, 26, bar); // header
        text("Marketplace", 10, 5, 0.55f, ink);
        rect(316, 4, 78, 18, box);
        coin(321, 8);
        text(s, 337, 6, 0.45f, gold);
        rect(256, 34, 136, 150, box); // info panel
        rect(256, 34, 136, 3, shader >= 0 ? green : blue);
        text(names[sel], 324, 46, 0.6f, white, true);
        text(shader >= 0 ? "Shader" : "Add-On", 324, 70, 0.45f, bar, true);
        text("BlockWorld3D", 324, 88, 0.4f, bar, true);
        const char *state = "View";
        char cost[24];
        if (sel == 2 || sel == 4) state = "Free";
        else if (sel == 6) state = bw::mobNewsOwned() ? "Owned" : "200 Play Coins";
        else if (shader >= 0 && (owned & shaderBit(shader))) state = shaderPick == shader + 1 ? "In use" : "Owned";
        else if (shader >= 0) { snprintf(cost, sizeof(cost), "%d Play Coins", price[shader]); state = cost; }
        text(state, 324, 122, 0.5f, gold, true);
        rect(274, 148, 100, 24, green);
        text("Press A", 324, 153, 0.45f, white, true);
        text(msg, 200, 196, 0.5f, white, true);
        text(shader >= 0 && shader != 1 ? "D-Pad: move   L/R: screenshots   B: back" : "D-Pad: move   X: library   B: back", 200, 220, 0.4f, bar, true);

        C2D_TargetClear(bottom, dark);
        C2D_SceneBegin(bottom);
        rect(0, 0, 320, 24, bar);
        text("<  Marketplace", 8, 4, 0.5f, ink);
        rect(226, 3, 92, 18, box);
        coin(231, 7);
        text(s, 247, 5, 0.45f, gold);
        rect(0, 24, 30, 216, RGB(48, 50, 52));
        for (int i = 0; i < 3; i++) rect(7, 32 + i * 5, 16, 2, white);
        for (int i = 0; i < 3; i++) marketIcon(i ? i + 2 : 1, 3, 59 + i * 32);
        const char *cats[5] = {"Skin Packs", "Mods", "Add-ons", "Library", "Worlds"};
        for (int i = 0; i < 5; i++) {
            bevel(33 + i * 57, 26, 55, 28, bar);
            text(cats[i], 60 + i * 57, 34, 0.34f, ink, true);
        }
        for (int r = 0; r < 2; r++) {
            const int y = 70 + r * 94;
            text(r ? "Shaders" : "Add-Ons: Apply to your own Worlds!", 34, y - 13, 0.4f, white);
            bevel(31, y, 14, 76, bar);
            bevel(305, y, 14, 76, bar);
            text("<", 38, y + 30, 0.45f, ink, true);
            text(">", 312, y + 30, 0.45f, ink, true);
            for (int k = 0; k < PER && page[r] * PER + k < len[r]; k++) {
                const int n = page[r] * PER + k, i = start[r] + n, x = 46 + k * 65;
                if (r == row && n == col) rect(x - 1, y - 1, 65, 78, white);
                rect(x, y, 63, 76, box);
                rect(x + 2, y + 2, 59, 43, dark);
                if (i < ADDONS) {
                    addonTile(i >= 9 ? i + 1 : i, x + 14, y + 6, 35, box);
                    rect(x + 2, y + 36, 32, 9, blue);
                    text("Add-On", x + 4, y + 36, 0.28f, white);
                } else {
                    const int j = i - ADDONS;
                    if (pics[j].ok) drawCardPic(pics[j], x + 2, y + 2, 59, 43);
                    else landscape(x + 2, y + 2, 59, 43, shaderPacks[j]);
                    rect(x + 41, y + 2, 20, 9, green);
                    text("New", x + 43, y + 2, 0.28f, white);
                }
                text(names[i], x + 4, y + 49, 0.38f, white);
                if (i == 2 || i == 4) text("Free", x + 4, y + 65, 0.34f, gold);
                else if (i == 6 && bw::mobNewsOwned()) text("Owned", x + 4, y + 65, 0.34f, gold);
                else if (i == 6) { coin(x + 4, y + 65); text("200", x + 16, y + 65, 0.34f, gold); }
                else if (i < ADDONS) text("View", x + 4, y + 65, 0.34f, gold);
                else if (owned & shaderBit(i - ADDONS)) text(shaderPick == i - ADDONS + 1 ? "In use" : "Owned", x + 4, y + 65, 0.34f, gold);
                else { coin(x + 4, y + 65); snprintf(s, sizeof(s), "%d", price[i - ADDONS]); text(s, x + 16, y + 65, 0.34f, gold); snprintf(s, sizeof(s), wallet < 0 ? "--" : "%d", wallet); }
            }
        }
        C3D_FrameEnd(0);
    }
    C3D_FrameBegin(C3D_FRAME_SYNCDRAW); // wait for the GPU before freeing
    C3D_FrameEnd(0);
    if (hasPhoto) C3D_TexDelete(&photoTex);
    for (CardPic &p : pics)
        if (p.ok) C3D_TexDelete(&p.tex);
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
    const char *shaderName[SHADERS] = {"Aether", "Clear Day", "Frutiger"};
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
        const u8 pink[3] = {236, 150, 188}, bark[3] = {105, 76, 45};
        const u8 *base = h.block == LEAFP ? pink : h.block == LOGP ? bark : c[h.block < 8 ? h.block : 1];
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
    bw::skyKind = 0;
    sakura = true; // the preview shows a new world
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

// Dressing Room opened from the pause menu: your character changes right away
static void pauseDress(C3D_RenderTarget *top, C3D_RenderTarget *bottom) {
    runDressing(top, bottom);
    frontView(bw::playerSkin);
    const u8 *arm = fullSkin[18][2];
    bw::handColor = fullOn ? C2D_Color32(arm[0], arm[1], arm[2], 255) : 0xFF87AFE6;
}
// a checklist of things you've done, worked out from your saved game
static void achIcon(int i, float x, float y, float p, bool done) { // our own 8x8 pictures
    static const char *art[9][8] = {
        {"...rr...", "..rrrr..", ".rrrrrr.", "rrrrrrrr", ".wwwwww.", ".wbbwyw.", ".wbbwww.", ".wbbwww."}, // house
        {"........", "..cccc..", ".cwwccc.", "ccwccccc", ".cccccc.", "..cccc..", "...cc...", "........"}, // diamond
        {"..bbbb..", ".byyyyb.", ".ywyywy.", "..yyyy..", ".rrrrrr.", "yrrrrrry", "..bbbb..", "..b..b.."}, // person
        {"..yyyy..", ".ywwyyy.", ".ywyyyy.", ".yyyyyy.", "..yyyy..", "...cc...", "...ww...", "...cc..."}, // bulb
        {"...gg...", "...gg...", "........", ".gg..gg.", ".gg..gg.", "gggggggg", "gggggggg", "gggggggg"}, // blocks
        {"..y..y..", ".yy.yy..", "..yyy.y.", ".yyy.yy.", "..yyyy..", "...gy...", "...g....", "..ggg..."}, // wheat
        {".rr..rr.", "rrrrrrrr", "rwrrrrrr", "rrrrrrrr", ".rrrrrr.", "..rrrr..", "...rr...", "........"}, // heart
        {"bbbbbbbb", "bppppppb", "bpwppppb", "bppppppb", "bppppwpb", "bppppppb", "bppwpppb", "bbbbbbbb"}, // portal
        {"w......w", "ww....ww", ".bbbbbb.", "bpbbbbpb", "bbbbbbbb", ".bbbbbb.", "..b..b..", "..bbbb.."}, // dragon
    };
    for (int r = 0; r < 8; r++)
        for (int c = 0; c < 8; c++) {
            const char k = art[i][r][c];
            if (k == '.') continue;
            u32 col = k == 'r' ? RGB(230, 90, 110) : k == 'w' ? RGB(250, 245, 235) : k == 'b' ? RGB(120, 80, 55)
                    : k == 'y' ? RGB(255, 205, 80) : k == 'c' ? RGB(90, 215, 235) : k == 'p' ? RGB(190, 90, 240) : RGB(110, 200, 90);
            if (!done) col = k == 'w' ? RGB(150, 150, 155) : RGB(105, 105, 112);
            rect(x + c * p, y + r * p, p, p, col);
        }
}
static void runAchievements(C3D_RenderTarget *top, C3D_RenderTarget *bottom, bool hasWorld) {
    bool skin = fullOn, shader = false;
    for (int i = 0; i < SHOP_SKINS; i++) skin = skin || gems.owned[i];
    for (int i = 0; i < SHADERS; i++) shader = shader || (owned & shaderBit(i));
    const int got = bw::achBits();
    const char *names[9] = {"Home sweet home", "Shiny!", "New look", "Bright ideas", "Add-on fan",
                            "First harvest", "Animal friend", "Into the Nether", "Dragon slayer"};
    const char *how[9] = {"Create a world", "Have a diamond", "Buy or import a skin", "Buy a shader", "Add an add-on",
                          "Harvest a grown crop", "Feed a farm animal", "Go through a portal", "Defeat the Ender Dragon"};
    const bool done[9] = {hasWorld, gems.diamonds > 0, skin, shader, !listPacks().empty(),
                          (got & bw::ACH_HARVEST) != 0, (got & bw::ACH_FEED) != 0, (got & bw::ACH_NETHER) != 0, (got & bw::ACH_DRAGON) != 0};
    const int points[9] = {5, 10, 10, 10, 5, 10, 10, 15, 25};
    int total = 0, score = 0, frame = 0;
    for (int i = 0; i < 9; i++) if (done[i]) total++, score += points[i];
    const char *tabs[3] = {"All", "To do", "Done"};
    const u32 white = RGB(255, 255, 255), grey = RGB(190, 190, 198), ink = RGB(36, 30, 44),
              panel = RGB(62, 54, 74), pink = RGB(255, 178, 204), gold = RGB(255, 205, 80);
    int filter = 0, sel = 0;
    while (aptMainLoop()) {
        hidScanInput();
        touchPosition t = {};
        u32 down = hidKeysDown();
        if (down & KEY_TOUCH) hidTouchRead(&t);
        if ((down & (KEY_B | KEY_START)) || ((down & KEY_TOUCH) && hit(t, 4, 4, 34, 24))) break;
        if (down & KEY_Y) filter = (filter + 1) % 3;
        for (int i = 0; (down & KEY_TOUCH) && i < 3; i++)
            if (hit(t, 44 + i * 92, 4, 88, 24)) filter = i;
        int list[9], n = 0;
        for (int i = 0; i < 9; i++)
            if (!filter || done[i] == (filter == 2)) list[n++] = i;
        int at = 0;
        for (int k = 0; k < n; k++) if (list[k] == sel) at = k;
        if (n) {
            if (down & KEY_RIGHT) at = (at + 1) % n;
            if (down & KEY_LEFT) at = (at + n - 1) % n;
            if ((down & KEY_DOWN) && at + 3 < n) at += 3;
            if ((down & KEY_UP) && at >= 3) at -= 3;
            for (int k = 0; (down & KEY_TOUCH) && k < n; k++)
                if (hit(t, 6 + k % 3 * 104, 32 + k / 3 * 69, 100, 67)) at = k;
            sel = list[at];
        }
        char s[32];
        C3D_FrameBegin(C3D_FRAME_SYNCDRAW);
        C2D_TargetClear(top, ink);
        C2D_SceneBegin(top);
        scene(++frame, 0, false);
        pixelText("Achievements", 200, 8, 2, white);
        rect(10, 36, 120, 76, panel); // how far along you are
        snprintf(s, sizeof(s), "%d%%", total * 100 / 9);
        text(s, 70, 42, 1.1f, white, true);
        snprintf(s, sizeof(s), "%d of 9 done", total);
        text(s, 70, 78, 0.45f, grey, true);
        rect(20, 98, 100, 6, ink);
        rect(20, 98, total * 100 / 9, 6, pink);
        rect(10, 118, 120, 44, panel);
        text("In progress", 18, 122, 0.4f, grey);
        snprintf(s, sizeof(s), "%d", 9 - total);
        text(s, 18, 139, 0.5f, white);
        rect(10, 168, 120, 44, panel);
        text("Points", 18, 172, 0.4f, grey);
        snprintf(s, sizeof(s), "%d / 100", score);
        text(s, 18, 189, 0.5f, gold);
        rect(140, 36, 250, 176, panel); // the one you picked
        if (n) {
            achIcon(sel, 233, 50, 8, done[sel]);
            text(names[sel], 265, 126, 0.65f, white, true);
            text(how[sel], 265, 154, 0.5f, grey, true);
            snprintf(s, sizeof(s), "%s  +%d pts", done[sel] ? "Unlocked" : "Locked", points[sel]);
            text(s, 265, 184, 0.45f, done[sel] ? gold : grey, true);
        } else text("Nothing here yet", 265, 114, 0.55f, grey, true);
        text("Y: filter   B: back", 200, 220, 0.4f, grey, true);

        C2D_TargetClear(bottom, ink);
        C2D_SceneBegin(bottom);
        scene(frame, 40, false);
        rect(4, 4, 34, 24, panel);
        text("<", 21, 7, 0.55f, white, true);
        for (int i = 0; i < 3; i++) {
            rect(44 + i * 92, 4, 88, 24, i == filter ? pink : panel);
            text(tabs[i], 88 + i * 92, 8, 0.45f, i == filter ? ink : white, true);
        }
        for (int k = 0; k < n; k++) {
            const int i = list[k];
            const float x = 6 + k % 3 * 104, y = 32 + k / 3 * 69;
            rect(x, y, 100, 67, i == sel ? white : done[i] ? gold : RGB(95, 86, 108));
            rect(x + 3, y + 3, 94, 61, panel);
            rect(x + 3, y + 3, 94, 42, done[i] ? RGB(92, 70, 112) : RGB(48, 42, 58));
            achIcon(i, x + 34, y + 8, 4, done[i]);
            text(names[i], x + 50, y + 48, 0.36f, done[i] ? white : grey, true);
        }
        C3D_FrameEnd(0);
    }
}
// Play menu: the list is on the top screen, the touch buttons are below
static void worldPicture(float x, float y, float w, float h) {
    rect(x, y, w, h * 0.45f, RGB(120, 190, 255));
    rect(x, y + h * 0.45f, w, h * 0.2f, RGB(90, 170, 60));
    rect(x, y + h * 0.65f, w, h * 0.35f, RGB(130, 90, 60));
}
static void drawWorldsTop(int cur) {
    const u32 edge = RGB(20, 20, 20), face = RGB(198, 198, 198), body = RGB(49, 50, 52),
              card = RGB(78, 79, 81), white = RGB(255, 255, 255), grey = RGB(185, 185, 190),
              green = RGB(60, 133, 39), ink = RGB(40, 40, 42);
    rect(48, 34, 304, 204, edge);
    rect(50, 36, 300, 200, face);
    rect(54, 40, 292, 194, body);
    rect(48, 6, 100, 30, edge);
    rect(50, 8, 96, 30, face);
    char s[24];
    snprintf(s, sizeof(s), "Worlds %d", count);
    text(s, 98, 12, 0.5f, ink, true);
    bool onCreate = cur < 0 || !count;
    rect(58, 44, 284, 32, onCreate ? white : edge);
    rect(60, 46, 280, 28, green);
    rect(60, 46, 280, 2, C2D_Color32(255, 255, 255, 90));
    text("Create New", 200, 51, 0.6f, white, true);
    text("Worlds", 60, 79, 0.45f, white);
    if (!count) text("No worlds yet", 200, 140, 0.55f, grey, true);
    int first = cur < 3 ? 0 : cur - 2;
    for (int i = 0; i < 3 && first + i < count; i++) {
        const World &w = worlds[first + i];
        float y = 95 + i * 46;
        rect(58, y, 242, 44, first + i == cur ? white : edge);
        rect(60, y + 2, 238, 40, card);
        worldPicture(64, y + 5, 46, 34);
        text(w.name, 116, y + 4, 0.5f, white);
        text(w.mode == 2 ? "Survival" : "Creative", 116, y + 23, 0.42f, grey);
        text(w.date, 244, y + 23, 0.42f, grey);
        rect(302, y, 40, 44, edge);
        rect(304, y + 2, 36, 40, card);
        for (int k = 0; k < 6; k++) rect(313 + k * 3, y + 25 - k * 3, 5, 5, white); // pencil
        rect(310, y + 30, 4, 4, white);
        rect(316, y + 33, 16, 2, white);
    }
    if (count > 3) { // scroll bar
        float size = 136.0f * 3 / count;
        rect(343, 95 + first * (136.0f - size) / (count - 3), 3, size, face);
    }
}
static void drawWorldsBottom(int cur, const char *message) {
    const u32 dark = RGB(30, 30, 30), slate = RGB(75, 75, 80), green = RGB(60, 133, 39),
              white = RGB(255, 255, 255), grey = RGB(190, 190, 195);
    char s[24];
    snprintf(s, sizeof(s), "Worlds %d", count);
    button(8, 4, 304, 28, grey, dark, s, dark);
    button(8, 38, 304, 34, green, white, "Create New (X)");
    rect(8, 78, 304, 60, slate);
    if (count && cur >= 0) {
        const World &w = worlds[cur];
        worldPicture(14, 84, 64, 48);
        text(w.name, 86, 86, 0.55f, white);
        text(w.mode == 2 ? "Survival" : "Creative", 86, 110, 0.45f, grey);
        text(w.date, 250, 110, 0.45f, grey);
        button(8, 144, 196, 44, green, dark, "Play (A)");
        button(210, 144, 102, 44, slate, dark, "Edit (Y)");
    } else text(count ? "Press A to make a new world" : "Make your first world!", 160, 100, 0.5f, white, true);
    button(8, 196, 98, 36, slate, dark, "Up");
    button(111, 196, 98, 36, slate, dark, "Down");
    button(214, 196, 98, 36, slate, dark, "Back (B)");
    if (*message) text(message, 200, 122, 0.4f, white, true);
}

// Multiplayer: host or join a shared world over local wireless
static void runLan(C3D_RenderTarget *top, C3D_RenderTarget *bottom) {
    const char *msg = "";
    int frame = 0, want = 0;
    while (aptMainLoop()) {
        hidScanInput();
        u32 down = hidKeysDown();
        touchPosition t = {};
        if (down & KEY_TOUCH) hidTouchRead(&t);
        bool touched = down & KEY_TOUCH;
        if (want) { // the busy message is already on screen
            u32 seed = (u32)osGetTime();
            const bool ok = want == 1 ? bw::lanHost(seed) : bw::lanJoin(&seed);
            if (ok) {
                pauseMusic(true);
                const int marketPick = shaderPick;
                useWorld(seed, true);
                bw::skyKind = 0;
                sakura = true;
                frontView(bw::playerSkin);
                runWorld(seed, 1, 0, top, bottom); // creative, peaceful
                bw::lanStop();
                shaderPick = marketPick;
                saveShop();
                pauseMusic(false);
                return;
            }
            msg = want == 1 ? "Could not host. Is wireless on?" : "No game found. Host first!";
            want = 0;
        } else {
            if ((down & KEY_B) || (touched && hit(t, 60, 180, 200, 34))) return;
            if ((down & KEY_A) || (touched && hit(t, 60, 60, 200, 34))) { want = 1; msg = "Starting..."; }
            if ((down & KEY_X) || (touched && hit(t, 60, 110, 200, 34))) { want = 2; msg = "Searching..."; }
        }
        C3D_FrameBegin(C3D_FRAME_SYNCDRAW);
        frame++;
        C2D_TargetClear(top, RGB(64, 82, 62));
        C2D_SceneBegin(top);
        scene(frame);
        heading("MULTIPLAYER", 200, 50, 3);
        note("Local wireless, 2 players", 200, 120);
        if (*msg) note(msg, 200, 160);
        C2D_TargetClear(bottom, RGB(64, 82, 62));
        C2D_SceneBegin(bottom);
        scene(frame, 40);
        woodButton(60, 60, 200, 34, false, "Host game (A)");
        woodButton(60, 110, 200, 34, false, "Join game (X)");
        woodButton(60, 180, 200, 34, false, "Back (B)");
        C3D_FrameEnd(0);
    }
}

int main() {
    gfxInitDefault();
    C3D_Init(C3D_DEFAULT_CMDBUF_SIZE);
    C2D_Init(C2D_DEFAULT_MAX_OBJECTS * 3); // the pixel letters are many small squares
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
    pauseAddons = runAddonShop;
    pauseDressing = pauseDress;
    loadGems();
    loadPc();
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
    // main menu, laid out like the classic block game title screen
    const int MENU = 7;
    const char *menu[MENU] = {"Singleplayer", "Multiplayer", "Store: Add-ons & Mods", "Options...", "Quit Game", "", "Achievements"};
    const int mx[MENU] = {40, 40, 40, 40, 164, 286, 40}, my[MENU] = {24, 58, 92, 172, 172, 172, 126},
              mw[MENU] = {240, 240, 240, 116, 116, 28, 240}, mh[MENU] = {30, 30, 30, 30, 30, 30, 30};
    bool inWorlds = false;
    int sel = 0, cur = 0, frame = 0;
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
            if (down & (KEY_DOWN | KEY_RIGHT)) sel = (sel + 1) % MENU;
            if (down & (KEY_UP | KEY_LEFT)) sel = (sel + MENU - 1) % MENU;
            if (down & KEY_A) pick = sel;
            for (int i = 0; touched && i < MENU; i++)
                if (hit(t, mx[i], my[i], mw[i], mh[i])) sel = pick = i;
            if ((down & KEY_START) || pick == 4) break; // Quit Game
            if (down & KEY_X) { runModMaker(top, bottom); message = ""; }
            if (pick == 0) { inWorlds = true; message = ""; }
            if (pick == 1) { runLan(top, bottom); message = ""; }
            if (pick == 6) { runAchievements(top, bottom, count > 0); message = ""; }
            if (pick == 2) { runMarket(top, bottom); message = ""; }
            if (pick == 3) { runSettings(top, bottom); message = ""; }
            if (pick == 5) { runDressing(top, bottom); message = ""; }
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
            if ((down & KEY_B) || (touched && hit(t, 214, 196, 98, 36))) { inWorlds = false; message = ""; }
            if (inWorlds) {
                // cur = -1 means Create New is picked
                if (((down & KEY_DOWN) || (touched && hit(t, 111, 196, 98, 36))) && cur + 1 < count) cur++;
                if (((down & KEY_UP) || (touched && hit(t, 8, 196, 98, 36))) && cur > -1) cur--;
                int open = -1, edit = -1;
                bool picked = count && cur >= 0;
                bool create = (down & KEY_X) || (touched && hit(t, 8, 38, 304, 34)) || ((down & KEY_A) && !picked);
                if (picked && ((down & KEY_A) || (touched && hit(t, 8, 144, 196, 44)))) open = cur;
                if (picked && ((down & KEY_Y) || (touched && hit(t, 210, 144, 102, 44)))) edit = cur;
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
                    sakura = w.sakura == 1;
                    bw::skyKind = w.sakura >= 2 ? w.sakura - 1 : 0;
                    if (fullOn) { // your arm in the game takes the imported skin's color
                        const u8 *arm = fullSkin[18][2];
                        bw::handColor = C2D_Color32(arm[0], arm[1], arm[2], 255);
                    } else bw::handColor = 0xFF87AFE6;
                    if (w.shader == 1) shaderPick = 0;
                    else if (w.shader > 1 && (owned & shaderBit(w.shader - 2))) shaderPick = w.shader - 1;
                    frontView(bw::playerSkin); // your 3D character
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
        if (creating) { // sidebar on the left, the world's settings on the right (touch them below)
            static const Tex3DS_SubTexture sub = {200, 96, 0, 1, 200 / 256.0f, 1 - 96 / 128.0f};
            C2D_Image img = {&photo, &sub};
            const u32 back = RGB(72, 73, 74), line = RGB(35, 35, 36), light = RGB(208, 209, 212),
                      chosen = RGB(60, 133, 39), ink = RGB(40, 40, 42);
            auto left = [&](const char *str, float x, float y, u32 c) { pixelText(str, x + (strlen(str) * 7 - 2) / 2.0f, y, 1, c); };
            auto box = [&](float x, float y, float w, float h, bool on, const char *label) {
                button(x, y, w, h, on ? chosen : light, line, "");
                pixelText(label, x + w / 2, y + h / 2 - 4, 1, on ? white : ink);
                if (on) rect(x + w / 2 - 12, y + h - 4, 24, 2, white);
            };
            rect(0, 0, 400, 240, back);
            rect(108, 0, 3, 240, line);
            rect(5, 5, 100, 52, line);
            C2D_DrawImageAt(img, 7, 7, 0, nullptr, 0.48f, 0.5f);
            box(5, 62, 100, 28, true, "Create (A)");
            box(5, 93, 100, 28, false, "Cancel");
            const char *side[3] = {"General", "Add-ons", "Shader"};
            for (int i = 0; i < 3; i++) {
                rect(3, 128 + i * 32, 104, 30, newTab == i ? back : light);
                rect(3, 158 + i * 32, 104, 2, line);
                left(side[i], 24, 139 + i * 32, newTab == i ? white : ink);
                rect(9, 138 + i * 32, 10, 10, i == 0 ? RGB(190, 110, 60) : i == 1 ? RGB(80, 190, 70) : RGB(255, 214, 60));
            }
            left("World Name", 120, 14, white);
            rect(120, 28, 272, 28, line);
            rect(122, 30, 268, 24, RGB(52, 52, 54));
            left(newName, 130, 39, white);
            rect(111, 66, 289, 2, line);
            left("Default Game Mode", 120, 76, white);
            box(120, 90, 136, 32, newMode == 2, "Survival");
            box(256, 90, 136, 32, newMode == 1, "Creative");
            rect(111, 134, 289, 2, line);
            left("Difficulty", 120, 144, white);
            for (int i = 0; i < 4; i++) box(120 + i * 68, 158, 68, 32, i == newDiff, diffs[i]);
            rect(111, 204, 289, 2, line);
            left("L / R: change tab", 120, 218, light);
        } else if (inWorlds) {
            scene(frame);
            drawWorldsTop(cur);
        } else {
            scene(frame);
            // title: big stone letters with a dark edge
            float ty = 56;
            const u32 edge = RGB(30, 30, 30);
            pixelText("BLOCKWORLD3D", 200, ty + 5, 4, edge);
            for (int dx = -2; dx <= 2; dx += 4)
                for (int dy = -2; dy <= 2; dy += 4) pixelText("BLOCKWORLD3D", 200 + dx, ty + dy, 4, edge);
            pixelText("BLOCKWORLD3D", 200, ty, 4, RGB(222, 222, 222), RGB(150, 150, 150));
            pixelText("3DS EDITION", 201, ty + 41, 2, edge);
            pixelText("3DS EDITION", 200, ty + 40, 2, white);
            C3D_Mtx keep;
            C2D_ViewSave(&keep);
            C2D_ViewTranslate(338, ty + 34); // tilted, under the end of the title
            C2D_ViewRotate(-0.28f);
            // a new one every 20 seconds; a new row in the text keeps it narrow
            static const char *splashes[][3] = {{"Technoblade", "never dies!"}, {"Made with", "AI!!"}, {"Kumusta ka?"},
                {"Made using", "only Android", "phone"}, {"Also try", "patting!"}, {"Mabuhay!"}, {"Kain tayo!"},
                {"Sakura", "season!"}, {"Build your", "dream home!"}, {"Now in 3D!"}, {"Also Try", "Aero life"}};
            const char *const *splash = splashes[osGetTime() / 20000 % (sizeof(splashes) / sizeof(splashes[0]))];
            for (int row = 0; row < 3 && splash[row]; row++) {
                pixelText(splash[row], 1, row * 9 + 1, 1, RGB(60, 55, 0));
                pixelText(splash[row], 0, row * 9, 1, RGB(255, 245, 40));
            }
            C2D_ViewRestore(&keep);
            if (*message) pixelText(message, 200, 200, 1, white);
            pixelText("BlockWorld3D v0.3", 60, 228, 1, white);
            pixelText("Made by Mhycakes", 340, 228, 1, white);
        }
        C2D_TargetClear(bottom, inWorlds ? panel : RGB(64, 82, 62));
        C2D_SceneBegin(bottom);
        if (!inWorlds) {
            scene(frame, 40); // same view as the top screen (the bottom one is 40 px narrower on each side)
            for (int i = 0; i < MENU; i++) { // grey stone buttons, white outline when picked
                float x = mx[i], y = my[i], w = mw[i], h = mh[i];
                rect(x, y, w, h, i == sel ? white : RGB(0, 0, 0));
                rect(x + 2, y + 2, w - 4, h - 4, RGB(170, 170, 170));
                rect(x + 3, y + 3, w - 6, h - 6, RGB(112, 112, 112));
                rect(x + 2, y + h - 6, w - 4, 4, RGB(78, 78, 78));
                pixelText(menu[i], x + w / 2 + 1, y + h / 2 - 4, 1, RGB(40, 40, 40));
                pixelText(menu[i], x + w / 2, y + h / 2 - 5, 1, i == sel ? RGB(255, 255, 160) : white);
            }
            // the little person button opens the dressing room
            rect(297, 177, 6, 6, white); rect(294, 185, 12, 8, white);
            rect(296, 193, 3, 5, white); rect(301, 193, 3, 5, white);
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
                const char *packs[SHADERS + 1] = {"Off", "Aether", "Clear Day", "Frutiger"};
                for (int i = 0; i <= SHADERS; i++) {
                    bool have = !i || (owned & shaderBit(i - 1));
                    button(8 + (i % 4) * 77, 122 + (i / 4) * 33, 74, 31, i == newShader ? green : have ? grey : row, dark,
                           have ? packs[i] : "Locked", i == newShader || !have ? white : dark);
                }
                text("Buy the shader in the Market", 160, 186, 0.4f, grey, true);
            }
            button(8, 200, 304, 36, green, white, "CREATE");
        } else {
            scene(frame, 40); // the main menu panorama
            drawWorldsBottom(cur, message);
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
