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
    return total * 3;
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
    return n;
}
}
