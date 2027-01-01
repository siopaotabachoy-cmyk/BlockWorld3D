#pragma once
// Your 3D character for the third person views. Include after mobs.h
namespace bw {
static u8 playerSkin[32][16][4]; // front view of the skin you're wearing
const int PLAYERV = 16 * 32 * 36;

// Armor: 2 bits per piece (helmet, chest, legs, boots). 0 none, 1 wood, 2 stone, 3 diamond
static int armorWorn = 0;
static const u8 armorRgb[3][3] = {{178,132,80}, {150,150,158}, {110,220,215}};
static int armorTier(int worn, int piece) { return (worn >> (piece * 2)) & 3; }
// how much mob damage is blocked, in percent (full diamond = 63)
static int armorBlock(int worn) {
    const int points[4] = {1, 3, 2, 1};
    int total = 0;
    for (int i = 0; i < 4; i++) total += points[i] * armorTier(worn, i);
    return total ? total * 3 + 5 * upGet(worn, PROTECTION) : 0; // Protection needs armor on
}
// the armor tier covering a skin pixel, 0 = bare
static int armorAt(int c, int r) {
    if (r < 3 || (r < 6 && (c == 4 || c == 11))) return armorTier(armorWorn, 0);
    if (r < 8) return 0;
    if (r < 20) return (c < 4 || c >= 12) && r > 13 ? 0 : armorTier(armorWorn, 1);
    return armorTier(armorWorn, r < 28 ? 2 : 3);
}
// 8 x 8 picture of a piece, tier 0 = an empty grey slot
static void drawArmor(int piece, int tier, float x, float y, float px) {
    static const u8 art[4][8] = {{0x00,0x3C,0x7E,0xFF,0xC3,0xC3,0x00,0x00},
                                 {0xC3,0xE7,0xFF,0x7E,0x7E,0x7E,0x7E,0x00},
                                 {0x7E,0x7E,0x66,0x66,0x66,0x66,0x66,0x00},
                                 {0x00,0x00,0x66,0x66,0x66,0xE7,0xE7,0x00}};
    u32 color = tier ? C2D_Color32(armorRgb[tier - 1][0], armorRgb[tier - 1][1], armorRgb[tier - 1][2], 255)
                     : C2D_Color32(96, 66, 62, 70);
    for (int r = 0; r < 8; r++)
        for (int c = 0; c < 8; c++)
            if (art[piece][r] & (128 >> c)) C2D_DrawRectSolid(x + c * px, y + r * px, 0, px, px, color);
}

// which body part a skin pixel is: 0 head, 1 body, 2-3 arms, 4-5 legs, -1 nothing
static int skinPartAt(int c, int r) {
    if (c < 0 || c > 15 || r < 0 || r > 31 || !playerSkin[r][c][3]) return -1;
    if (r < 8) return 0;
    if (r < 20) return c < 4 ? 2 : c >= 12 ? 3 : 1;
    return c < 8 ? 4 : 5;
}
// elytra on your back: 0 none, 1 folded, 2 spread, 3 rocket push (swept back)
static int wingsWorn = 0;
// bit 17 of the gear: you own an elytra. bit 19: you took it off
static bool elytraWorn(int gear) { return (gear >> 17 & 1) && !(gear >> 19 & 1); }
static int wingMesh(Vtx *v, int n, float x, float y, float z, float yaw) {
    if (!wingsWorn) return n;
    const float s = sinf(yaw), co = cosf(yaw), shoulder = 22 * 1.8f / 32;
    const bool open = wingsWorn > 1;
    const float flap = wingsWorn == 2 ? sinf((osGetTime() % 1600) / 1600.0f * 6.2832f) * 0.05f : 0;
    const float sweep = wingsWorn == 3 ? 0.35f : 0.12f;
    // one wing seen from behind: how far out, how far up. 0 is the shoulder
    static const float o[10][2] = {{0.03f, 0.02f}, {0.52f, 0.13f}, {1.27f, 0.20f}, {1.66f, 0.14f}, {1.32f, 0.04f},
                                   {1.10f, -0.09f}, {0.75f, -0.09f}, {0.55f, -0.27f}, {0.25f, -0.26f}, {0.04f, -0.19f}};
    for (int side = -1; side <= 1; side += 2) {
        auto put = [&](float ox, float oy, float back, const u8 *c) {
            float px, up, pz = -0.14f - back;
            if (open) px = ox, up = oy + flap * ox, pz -= ox * sweep;
            else px = ox * 0.22f + 0.02f, up = oy * 0.6f - ox * 0.62f;
            px *= side;
            v[n++] = {x + px * co + pz * s, y + shoulder + up, z - px * s + pz * co,
                      (23 % 4 * 16 + 8) / 64.0f, 1 - (23 / 4 * 16 + 8) / 512.0f, c[0], c[1], c[2], 0};
        };
        auto tri = [&](const float *a, const float *b, const float *c, float back, const u8 *col) {
            put(a[0], a[1], back, col); put(b[0], b[1], back, col); put(c[0], c[1], back, col);
            put(a[0], a[1], back, col); put(c[0], c[1], back, col); put(b[0], b[1], back, col); // both sides
        };
        auto line = [&](const float *a, const float *b, float w, const u8 *col) {
            const float a2[2] = {a[0], a[1] - w}, b2[2] = {b[0], b[1] - w};
            tri(a, b, b2, 0.008f, col);
            tri(a, b2, a2, 0.008f, col);
        };
        static const u8 skin[3] = {170, 157, 194}, rib[3] = {108, 92, 146}, edge[3] = {66, 50, 96}, top[3] = {232, 224, 245};
        for (int i = 1; i < 9; i++) tri(o[0], o[i], o[i + 1], 0, skin);
        for (int i = 3; i <= 7; i++)
            if (i != 6) line(o[0], o[i], 0.022f, rib);
        for (int i = 3; i < 9; i++) line(o[i], o[i + 1], 0.028f, edge);
        line(o[9], o[0], 0.02f, edge);
        for (int i = 0; i < 3; i++) line(o[i], o[i + 1], 0.04f, top);
    }
    return n;
}
// x y z = feet, swing = arm and leg angle while walking
static int playerMesh(Vtx *v, float x, float y, float z, float yaw, float swing, bool sit) {
    const float u = 1.8f / 32, s = sinf(yaw), co = cosf(yaw);
    int n = 0;
    for (int r = 0; r < 32; r++)
        for (int c = 0; c < 16; c++) {
            int part = skinPartAt(c, r);
            if (part < 0) continue;
            float x1 = (8 - c) * u, x0 = x1 - u, y1 = (32 - r) * u, y0 = y1 - u;
            float d = (part ? 2 : 4) * u, angle = 0, pivot = 0;
            if (part == 2 || part == 3) { pivot = 22 * u; angle = part == 2 ? swing : -swing; }
            if (part >= 4) { pivot = 12 * u; angle = sit ? -1.5708f : part == 4 ? -swing : swing; }
            float as = sinf(angle), ac = cosf(angle);
            auto face = [&](const u8 *col, int light, const float (&q)[4][3]) {
                const int order[6] = {0, 1, 2, 0, 2, 3};
                for (int i : order) {
                    float px = q[i][0], dy = q[i][1] - pivot, pz = q[i][2];
                    float py = pivot + dy * ac - pz * as;
                    pz = dy * as + pz * ac;
                    v[n++] = {x + px * co + pz * s, y + py, z - px * s + pz * co,
                              (23 % 4 * 16 + 8) / 64.0f, 1 - (23 / 4 * 16 + 8) / 512.0f, // the white tile
                              (u8)(col[0] * light / 255), (u8)(col[1] * light / 255), (u8)(col[2] * light / 255), 0};
                }
            };
            const u8 *front = playerSkin[r][c];
            const u8 *back = part == 0 && playerSkin[0][c][3] ? playerSkin[0][c] : front; // hair, not a second face
            if (int a = armorAt(c, r)) front = back = armorRgb[a - 1];
            face(front, 255, {{x0, y0, d}, {x1, y0, d}, {x1, y1, d}, {x0, y1, d}});
            face(back, 190, {{x0, y0, -d}, {x1, y0, -d}, {x1, y1, -d}, {x0, y1, -d}});
            if (skinPartAt(c - 1, r) != part) face(front, 210, {{x1, y0, -d}, {x1, y0, d}, {x1, y1, d}, {x1, y1, -d}});
            if (skinPartAt(c + 1, r) != part) face(front, 210, {{x0, y0, -d}, {x0, y0, d}, {x0, y1, d}, {x0, y1, -d}});
            if (skinPartAt(c, r - 1) != part) face(front, 240, {{x0, y1, -d}, {x1, y1, -d}, {x1, y1, d}, {x0, y1, d}});
            if (skinPartAt(c, r + 1) != part) face(front, 150, {{x0, y0, -d}, {x1, y0, -d}, {x1, y0, d}, {x0, y0, d}});
        }
    return wingMesh(v, n, x, y, z, yaw);
}
}
