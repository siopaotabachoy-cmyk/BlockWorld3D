#pragma once
// Your 3D character for the third person views. Include after mobs.h
namespace bw {
static u8 playerSkin[32][16][4]; // front view of the skin you're wearing
const int PLAYERV = 16 * 32 * 36;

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
                              (23 % 4 * 16 + 8) / 64.0f, 1 - (23 / 4 * 16 + 8) / 256.0f, // the white tile
                              (u8)(col[0] * light / 255), (u8)(col[1] * light / 255), (u8)(col[2] * light / 255), 0};
                }
            };
            const u8 *front = playerSkin[r][c];
            const u8 *back = part == 0 && playerSkin[0][c][3] ? playerSkin[0][c] : front; // hair, not a second face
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
