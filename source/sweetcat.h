#pragma once
// Sweet Potato Cat: grow it, cook it, feed a cat, and the add-on's own animation plays. Include after pets.h
#include <zlib.h>
#include "sweetcatdata.h"

namespace bw {
const int SWEET_PLOTS = 48, SWEET_FRAMES = 110, SWEET_PICK = 5; // seedPick 5 = sweet potato
const float SWEET_RIPE = 90, SWEET_TIME = 3.7f;
struct SweetPlot { int used, x, y, z; float grown; };
struct SweetSave { int raw, cooked; SweetPlot plot[SWEET_PLOTS]; };
static SweetSave sweet;
static bool sweetOn = false; // the add-on was bought
static Pet *sweetPet = nullptr; // the cat that is eating
static float sweetAt = 0;
static C3D_Tex sweetTex[3];
static bool sweetReady = false, sweetMovie = false; // crop pictures, cat animation
static Vtx *sweetQuads = nullptr;
const int SWEET_HAND = 100; // held item numbers: 100 raw (plant it), 101 baked (feed it)
const int BONE_HAND = SWEET_HAND + 2; // 102 = bone meal
static int boneMeal = 0;
const int BUCKET_HAND = SWEET_HAND + 3; // 103 empty, 104 water, 105 lava
static int buckets[3];
const int ROD_HAND = SWEET_HAND + 6, SHEARS_HAND = SWEET_HAND + 7; // 106, 107
// fishing rod and shears, 16 x 16. k outline, b/B wood, w line, r/R bobber, s/S steel, h/H handles
static const unsigned char *toolPixels(int tool) {
    static const char *art[2][16] = {
        {"..............kk", ".............kbk", "............kbBw", "...........kbBkw", "..........kbBk.w", ".........kbBk..w",
         "........kbBk...w", ".......kbBk....w", "......kbBk.....w", ".....khHk......w", "....khHk......rr", "...khHk.......RR",
         "..khHk........w.", ".kbBk...........", "kbBk............", "kkk............."},
        {"................", ".........kk.....", "........ksSk....", ".......kssSk....", "......kssSk..kk.", ".....kssSk..kSSk",
         "....kssSk..kssSk", "...ksSSkkkssSSk.", "...kSkkksssSSk..", "....k..kssSSk...", ".....kkkkSSkk...", "....khhHkkHk....",
         "...khk.kHkhhHk..", "...khk.kHkHkhk..", "...khhhHk.khhk..", "....kkkk...kk..."}};
    static unsigned char pix[2][16 * 16 * 4];
    static bool made = false;
    if (!made) {
        made = true;
        for (int n = 0; n < 2; n++)
            for (int y = 0; y < 16; y++)
                for (int x = 0; x < 16; x++) {
                    const char c = art[n][y][x];
                    if (c == '.') continue;
                    const unsigned rgb = c == 'k' ? 0x2A2420 : c == 'b' ? 0xB4854A : c == 'B' ? 0x7C5630 : c == 'w' ? 0xE8E8E8 : c == 'r' ? 0xE0433C :
                                         c == 'R' ? 0xF4F4F4 : c == 's' ? 0xEEF1F5 : c == 'S' ? 0x9AA2AE : c == 'h' ? 0xD0584C : 0x8E3430;
                    unsigned char *o = pix[n] + (y * 16 + x) * 4;
                    o[0] = rgb >> 16, o[1] = (rgb >> 8) & 255, o[2] = rgb & 255, o[3] = 255;
                }
    }
    return pix[tool];
}
// 16 x 16 pictures: the sweet potato ones, or a bucket drawn here
static const unsigned char *handPixels(int item) {
    if (item < 3) return sweetIcons[item];
    if (item >= 6) return toolPixels(item - 6);
    static unsigned char pix[3][16 * 16 * 4];
    static bool made = false;
    if (!made) {
        made = true;
        // o outline, H shine, L light, M metal, D shade, r rim, i inside (the contents)
        static const char *shape[16] = {
            "................", "....oooooooo....", "..oorrrrrrrroo..", ".orriiiiiiiirro.",
            ".oriiiiiiiiiiro.", ".orriiiiiiiirro.", ".oLrrrrrrrrrrDo.", ".oLHLMMMMMMMDDo.",
            "..oHLMMMMMMMDo..", "..oHLMMMMMMMDo..", "..oLHMMMMMMDDo..", "...oHLMMMMMDo...",
            "...oLLMMMMDDo...", "....ooMMDDoo....", "......oooo......", "................"};
        for (int k = 0; k < 3; k++)
            for (int y = 0; y < 16; y++)
                for (int x = 0; x < 16; x++) {
                    char c = shape[y][x];
                    // full buckets drip a little over the front
                    const bool drip = k && ((x == 5 && y >= 6 && y <= 8) || (x == 10 && y >= 6 && y <= 7));
                    if (c == '.') continue;
                    u32 rgb = c == 'o' ? 0x3A3C44 : c == 'H' ? 0xFFFFFF : c == 'L' ? 0xD8DCE2 : c == 'M' ? 0xAEB3BC : c == 'D' ? 0x757A86 : 0xE6E9EE;
                    if (c == 'i' || drip) {
                        if (k == 0) rgb = y == 3 ? 0x2E3038 : y == 4 ? 0x4A4D57 : 0x656975; // empty: you see inside
                        else if (k == 1) rgb = (x + y * 2) % 7 == 0 ? 0x7FB2FF : 0x2F6FE0;
                        else rgb = (x * 3 + y) % 5 == 0 ? 0xFFD23C : (x + y * 3) % 7 == 0 ? 0xD84A10 : 0xF7861C;
                    }
                    unsigned char *o = pix[k] + (y * 16 + x) * 4;
                    o[0] = rgb >> 16, o[1] = (rgb >> 8) & 255, o[2] = rgb & 255, o[3] = 255;
                }
    }
    return pix[item - 3];
}
static void bucketPath(char *out, size_t size, unsigned seed) { snprintf(out, size, "sdmc:/3ds/BlockWorld3D/w%u.bucket", seed); }
static void bonePath(char *out, size_t size, unsigned seed) { snprintf(out, size, "sdmc:/3ds/BlockWorld3D/w%u.bone", seed); }
static int sweetCount(int item) { return item >= 6 ? 1 : item >= 3 ? buckets[item - 3] : item == 2 ? boneMeal : item ? sweet.cooked : sweet.raw; }
static void sweetIcon(int cooked, float x, float y) { // 24 x 24
    for (int i = 0; i < 256; i++) {
        const unsigned char *c = handPixels(cooked) + i * 4;
        if (c[3] > 127) C2D_DrawRectSolid(x + i % 16 * 1.5f, y + i / 16 * 1.5f, 0, 1.5f, 1.5f, C2D_Color32(c[0], c[1], c[2], 255));
    }
}

// the held item in 3D: every pixel of the add-on's picture becomes a little block
static int sweetMesh(Vtx *v, int cooked) {
    int n = 0;
    const float px = 1.0f / 16, deep = 0.065f;
    const float u = (23 % 4 * 16 + 8) / 64.0f, t = 1 - (23 / 4 * 16 + 8) / 512.0f; // one spot of the white tile
    auto solid = [&](int x, int y) { return x >= 0 && y >= 0 && x < 16 && y < 16 && handPixels(cooked)[(y * 16 + x) * 4 + 3] > 127; };
    for (int y = 0; y < 16; y++)
        for (int x = 0; x < 16; x++) {
            if (!solid(x, y)) continue;
            const unsigned char *col = handPixels(cooked) + (y * 16 + x) * 4;
            const float x0 = x * px - 0.5f, x1 = x0 + px, y1 = 0.5f - y * px, y0 = y1 - px;
            auto face = [&](float ax, float ay, float az, float bx, float by, float bz,
                            float cx, float cy, float cz, float dx, float dy, float dz, int light) {
                const u8 r = col[0] * light / 255, g = col[1] * light / 255, b = col[2] * light / 255;
                const Vtx q[4] = {{ax, ay, az, u, t, r, g, b, 130}, {bx, by, bz, u, t, r, g, b, 130},
                                  {cx, cy, cz, u, t, r, g, b, 130}, {dx, dy, dz, u, t, r, g, b, 130}};
                const int order[6] = {0, 1, 2, 0, 2, 3};
                for (int i : order) v[n++] = q[i];
            };
            face(x0, y0, deep, x1, y0, deep, x1, y1, deep, x0, y1, deep, 255);
            face(x0, y0, -deep, x1, y0, -deep, x1, y1, -deep, x0, y1, -deep, 200);
            if (!solid(x - 1, y)) face(x0, y0, -deep, x0, y0, deep, x0, y1, deep, x0, y1, -deep, 180);
            if (!solid(x + 1, y)) face(x1, y0, -deep, x1, y0, deep, x1, y1, deep, x1, y1, -deep, 180);
            if (!solid(x, y - 1)) face(x0, y1, -deep, x1, y1, -deep, x1, y1, deep, x0, y1, deep, 235);
            if (!solid(x, y + 1)) face(x0, y0, -deep, x1, y0, -deep, x1, y0, deep, x0, y0, deep, 140);
        }
    return n;
}
static bool sweetUnpack(C3D_Tex &t, int size, const unsigned char *data, unsigned len) {
    if (!C3D_TexInit(&t, size, size, GPU_RGBA4)) return false;
    uLongf out = size * size * 2;
    if (uncompress((Bytef *)t.data, &out, data, len) != Z_OK) { C3D_TexDelete(&t); return false; }
    C3D_TexSetFilter(&t, size > 64 ? GPU_LINEAR : GPU_NEAREST, size > 64 ? GPU_LINEAR : GPU_NEAREST);
    C3D_TexFlush(&t);
    return true;
}
static void sweetPath(char *out, size_t size, unsigned seed) { snprintf(out, size, "sdmc:/3ds/BlockWorld3D/w%u.sweet", seed); }
static void loadSweet(unsigned seed) {
    sweetPet = nullptr;
    memset(&sweet, 0, sizeof(sweet));
    char bone[64];
    bonePath(bone, sizeof(bone), seed);
    boneMeal = 8; // a few to start with
    if (FILE *f = fopen(bone, "rb")) {
        if (fread(&boneMeal, sizeof(boneMeal), 1, f) != 1) boneMeal = 8;
        fclose(f);
    }
    memset(pools, 0, sizeof(pools));
    buckets[0] = 3, buckets[1] = buckets[2] = 0; // every world starts with three
    bucketPath(bone, sizeof(bone), seed);
    if (FILE *f = fopen(bone, "rb")) {
        if (fread(buckets, sizeof(buckets), 1, f) != 1 || fread(pools, sizeof(pools), 1, f) != 1) {
            memset(pools, 0, sizeof(pools));
            buckets[0] = 3, buckets[1] = buckets[2] = 0;
        }
        fclose(f);
    }
    FILE *own = fopen(PACKS_DIR "/Sweet Potato Cat/mob2.bin", "rb");
    sweetOn = own != nullptr;
    if (own) fclose(own);
    if (!sweetOn) return;
    char path[64];
    sweetPath(path, sizeof(path), seed);
    bool ok = false;
    if (FILE *f = fopen(path, "rb")) { ok = fread(&sweet, sizeof(sweet), 1, f) == 1; fclose(f); }
    if (!ok) { memset(&sweet, 0, sizeof(sweet)); sweet.raw = 4; } // a few to start your first patch
    bool plants = false;
    for (const SweetPlot &s : sweet.plot) plants = plants || s.used;
    if (!plants && !sweet.raw && !sweet.cooked) sweet.raw = 4; // never stuck with no seeds
    if (!sweetReady) { // the small crop pictures, loaded once and kept
        if (!sweetQuads) sweetQuads = (Vtx *)linearAlloc((SWEET_PLOTS * 24 + 12) * sizeof(Vtx));
        sweetReady = sweetQuads && sweetUnpack(sweetTex[2], 64, sweetCrop, sizeof(sweetCrop));
    }
}
static void saveSweet(unsigned seed) {
    char bone[64];
    bonePath(bone, sizeof(bone), seed);
    if (FILE *f = fopen(bone, "wb")) { fwrite(&boneMeal, sizeof(boneMeal), 1, f); fclose(f); }
    bucketPath(bone, sizeof(bone), seed);
    if (FILE *f = fopen(bone, "wb")) { fwrite(buckets, sizeof(buckets), 1, f); fwrite(pools, sizeof(pools), 1, f); fclose(f); }
    if (!sweetOn) return;
    char path[64];
    sweetPath(path, sizeof(path), seed);
    if (FILE *f = fopen(path, "wb")) { fwrite(&sweet, sizeof(sweet), 1, f); fclose(f); }
}
static SweetPlot *sweetPlotAt(int x, int y, int z) {
    for (SweetPlot &s : sweet.plot)
        if (s.used && s.x == x && s.y == y && s.z == z) return &s;
    return nullptr;
}
static bool isCat(const Pet &p) {
    if (&p == &pets[PET_TYPES + 3]) return true; // Mochi
    char low[sizeof(p.name)] = "";
    for (int i = 0; i < (int)sizeof(low) - 1 && p.name[i]; i++) low[i] = tolower((unsigned char)p.name[i]);
    return !p.still && strstr(low, "cat");
}
// START on farmland: harvest, check or plant. true = the button was used
static bool sweetUse(const int *soil, int pick, bool creative, char *msg, size_t size) {
    if (!sweetOn) return false;
    const int x = soil[0], y = soil[1] + 1, z = soil[2];
    if (SweetPlot *s = sweetPlotAt(x, y, z)) {
        if (s->grown < SWEET_RIPE) snprintf(msg, size, "Sweet potato: %d%% grown", (int)(s->grown * 100 / SWEET_RIPE));
        else {
            const int got = 2 + rand() % 3; // 2 to 4, like the add-on
            dropItems(x, y, z, &sweet.raw, D_SWEET, got);
            s->used = 0;
            playSfx(SFX_BREAK);
            snprintf(msg, size, "Harvested %d sweet potatoes!", got);
        }
        return true;
    }
    if (pick != SWEET_PICK || y >= H || get(x, y, z)) return false;
    if (!creative && sweet.raw < 1) { snprintf(msg, size, "No raw sweet potatoes"); return true; }
    for (SweetPlot &s : sweet.plot)
        if (!s.used) {
            s = {1, x, y, z, 0};
            if (!creative) sweet.raw--;
            playSfx(SFX_PLACE);
            snprintf(msg, size, "Planted sweet potato");
            return true;
        }
    snprintf(msg, size, "Too many sweet potato plants");
    return true;
}
static bool sweetCook(char *msg, size_t size) {
    if (!sweetOn || sweet.raw < 1) return false;
    sweet.raw--;
    sweet.cooked++;
    playSfx(SFX_CRAFT);
    snprintf(msg, size, "Baked a sweet potato! (%d)", sweet.cooked);
    return true;
}
static bool sweetLoadMovie() {
    if (sweetMovie) return true;
    if (!sweetUnpack(sweetTex[0], 1024, sweetAnim0, sizeof(sweetAnim0))) return false;
    if (!sweetUnpack(sweetTex[1], 1024, sweetAnim1, sizeof(sweetAnim1))) { C3D_TexDelete(&sweetTex[0]); return false; }
    return sweetMovie = true;
}
// the cat you are looking at. generous, because cats are small and keep walking
static Pet *sweetAimCat(const float *eye, const float *aim) {
    for (float t = 0.3f; t < 5; t += 0.1f)
        for (Pet &p : pets) {
            if (!p.count || p.hidden || !isCat(p)) continue;
            const float x = eye[0] + aim[0] * t - p.x, y = eye[1] + aim[1] * t - p.y, z = eye[2] + aim[2] * t - p.z;
            if (x * x + z * z < 0.64f && y > -0.3f && y < 1.3f) return &p;
        }
    return nullptr;
}
// feeds it. raw = you are holding the raw one; either kind works
static void sweetFeed(Pet *p, bool raw, bool creative, char *msg, size_t size) {
    if (sweetPet) return;
    if (!creative && !sweet.raw && !sweet.cooked) { snprintf(msg, size, "You have no sweet potato"); return; }
    if (!sweetLoadMovie()) { snprintf(msg, size, "Not enough memory for the animation"); return; }
    if (!creative) {
        int &first = raw ? sweet.raw : sweet.cooked, &other = raw ? sweet.cooked : sweet.raw;
        if (first > 0) first--;
        else other--;
    }
    sweetPet = p;
    p->hidden = true; // the animation takes its place
    sweetAt = 0;
    playSfx(SFX_EAT);
    snprintf(msg, size, "You fed %s", p->name);
}
// the sweet potato plant in your crosshair (its soil goes in "soil")
static bool sweetAimPlot(const float *eye, const float *aim, float reach, int *soil) {
    for (float t = 0.2f; t < reach; t += 0.05f) {
        const int x = (int)floorf(eye[0] + aim[0] * t), y = (int)floorf(eye[1] + aim[1] * t), z = (int)floorf(eye[2] + aim[2] * t);
        if (sweetPlotAt(x, y, z)) { soil[0] = x; soil[1] = y - 1; soil[2] = z; return true; }
    }
    return false;
}
// call only in the normal world
static void updateSweet(float dt) {
    if (sweetPet && (sweetAt += dt) >= SWEET_TIME) { sweetPet->hidden = false; sweetPet = nullptr; }
    if (!sweetOn) return;
    for (SweetPlot &s : sweet.plot) {
        if (!s.used) continue;
        if (get(s.x, s.y - 1, s.z) != FARMLAND || get(s.x, s.y, s.z)) { s.used = 0; sweet.raw++; continue; } // dug up
        if (s.grown < SWEET_RIPE) s.grown += dt;
    }
}
static void drawSweet(C3D_BufInfo *buffers, Vtx *world, C3D_Tex *worldTex, float camYaw) {
    if (!sweetReady || !sweetOn) return;
    int n = 0;
    auto card = [&](float ax, float az, float bx, float bz, float low, float high, float u0, float u1, float v0, float v1) { // both sides
        const Vtx a = {ax, low, az, u0, v0, 255, 255, 255, 0}, b = {bx, low, bz, u1, v0, 255, 255, 255, 0},
                  c = {bx, high, bz, u1, v1, 255, 255, 255, 0}, d = {ax, high, az, u0, v1, 255, 255, 255, 0};
        const Vtx q[12] = {a, b, c, a, c, d, a, c, b, a, d, c};
        memcpy(sweetQuads + n, q, sizeof(q));
        n += 12;
    };
    for (const SweetPlot &s : sweet.plot) {
        if (!s.used) continue;
        const int stage = s.grown >= SWEET_RIPE ? 3 : (int)(s.grown * 3 / SWEET_RIPE);
        const float u0 = stage * 0.25f, u1 = u0 + 0.25f;
        card(s.x + 0.1f, s.z + 0.1f, s.x + 0.9f, s.z + 0.9f, s.y, s.y + 1, u0, u1, 0.75f, 1);
        card(s.x + 0.1f, s.z + 0.9f, s.x + 0.9f, s.z + 0.1f, s.y, s.y + 1, u0, u1, 0.75f, 1);
    }
    const int crops = n;
    int frame = (int)(sweetAt * 30);
    frame = frame > SWEET_FRAMES - 1 ? SWEET_FRAMES - 1 : frame;
    if (sweetPet) { // same size and height as the add-on's particle: 0.92 x 1.44 blocks, facing you
        const float rx = cosf(camYaw) * 0.46f, rz = -sinf(camYaw) * 0.46f;
        const int k = frame % 70;
        const float u = k % 10 * 100 / 1024.0f, v = 1 - k / 10 * 144 / 1024.0f;
        card(sweetPet->x - rx, sweetPet->z - rz, sweetPet->x + rx, sweetPet->z + rz, sweetPet->y, sweetPet->y + 1.44f,
             u, u + 100 / 1024.0f, v - 144 / 1024.0f, v);
    }
    if (!n) return;
    GSPGPU_FlushDataCache(sweetQuads, n * sizeof(Vtx));
    BufInfo_Init(buffers);
    BufInfo_Add(buffers, sweetQuads, sizeof(Vtx), 3, 0x210);
    C3D_SetBufInfo(buffers);
    if (crops) {
        C3D_TexBind(0, &sweetTex[2]);
        C3D_DrawArrays(GPU_TRIANGLES, 0, crops);
    }
    if (n > crops) {
        C3D_TexBind(0, &sweetTex[frame / 70]);
        C3D_DrawArrays(GPU_TRIANGLES, crops, n - crops);
    }
    BufInfo_Init(buffers);
    BufInfo_Add(buffers, world, sizeof(Vtx), 3, 0x210);
    C3D_SetBufInfo(buffers);
    C3D_TexBind(0, worldTex);
}
}
