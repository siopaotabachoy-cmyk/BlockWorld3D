#pragma once
// Minecraft-style mining: pixel cracks in 10 stages on the block, plus flying bits.
// Include inside the game, after isCube/get and dreamsky.h

namespace bw {
struct Bit { float x, y, z, vx, vy, vz, life; u8 r, g, b; };
const int MAXBIT = 64;
static Bit bits[MAXBIT];
static u8 crack[16][16]; // the stage (0 to 9) when each pixel shows up. 255 = never
static bool crackMade = false;

// one crack that wanders away from (x, y). it grows from stage "from" to stage 9
static void crackArm(unsigned &n, float x, float y, float angle, int steps, int from) {
    for (int i = 0; i < steps; i++) {
        n = n * 1103515245u + 12345u;
        angle += ((int)((n >> 16) % 100) - 50) / 55.0f;
        x += cosf(angle);
        y += sinf(angle);
        const int px = (int)floorf(x), py = (int)floorf(y);
        if (px < 0 || py < 0 || px > 15 || py > 15) return;
        const int stage = from + i * (10 - from) / steps;
        if (stage < crack[py][px]) crack[py][px] = (u8)stage;
    }
}
static void makeCracks() {
    memset(crack, 255, sizeof(crack));
    crack[7][7] = crack[8][8] = crack[7][8] = 0;
    unsigned n = 2024;
    for (int i = 0; i < 6; i++) crackArm(n, 8, 8, i * 1.047f + 0.3f, 11, 0);
    for (int i = 0; i < 10; i++) { // side branches, for the later stages
        const float a = i * 0.628f;
        crackArm(n, 8 + cosf(a) * 3.5f, 8 + sinf(a) * 3.5f, a + (i % 2 ? 1.3f : -1.3f), 5, 3 + i % 6);
    }
    crackMade = true;
}
static void addBit(float x, float y, float z, float vx, float vy, float vz, float life, const int *col) {
    for (Bit &b : bits) {
        if (b.life > 0) continue;
        const int shade = 65 + rand() % 50; // every piece a little lighter or darker
        auto tone = [&](int c) { int v = c * shade / 100; return (u8)(v > 255 ? 255 : v); };
        b = {x, y, z, vx, vy, vz, life, tone(col[0]), tone(col[1]), tone(col[2])};
        return;
    }
}
static float spread() { return (rand() % 200 - 100) / 100.0f; } // -1 to 1
// call when a block breaks
static void burstMine(const int *cell, const int *col) {
    for (int i = 0; i < 27; i++) {
        const float ox = (i % 3 + 0.5f) / 3, oy = (i / 3 % 3 + 0.5f) / 3, oz = (i / 9 + 0.5f) / 3;
        addBit(cell[0] + ox, cell[1] + oy, cell[2] + oz, (ox - 0.5f) * 3 + spread() * 0.4f, (oy - 0.3f) * 3,
               (oz - 0.5f) * 3 + spread() * 0.4f, 0.45f + (rand() % 40) / 100.0f, col);
    }
}
// cell is null when you are not mining. done goes from 0 to 1. focal matches the field of view
static void drawMining(float dt, const DreamCam &cam, const float *eye, float focal, const int *cell,
                       const int *normal, float done, const int *col, bool showBits) {
    if (!crackMade) makeCracks();
    auto screen = [&](float x, float y, float z, float &px, float &py, float &ahead) {
        const float dx = x - eye[0], dy = y - eye[1], dz = z - eye[2];
        ahead = cam.sy * cam.cps * dx + cam.sps * dy + cam.cy * cam.cps * dz;
        if (ahead < 0.15f) return false;
        px = 200 + (cam.cy * dx - cam.sy * dz) / ahead * focal;
        py = 120 - (-cam.sps * cam.sy * dx + cam.cps * dy - cam.sps * cam.cy * dz) / ahead * focal;
        return px > -100 && px < 500 && py > -100 && py < 340;
    };
    if (cell && isCube(get(cell[0], cell[1], cell[2]))) { // plants and furniture only get the bits
        const int stage = done >= 1 ? 9 : (int)(done * 10);
        const u32 dark = C2D_Color32(0, 0, 0, 165);
        for (int axis = 0; axis < 3; axis++) {
            const int side = eye[axis] > cell[axis] + 1 ? 1 : eye[axis] < cell[axis] ? -1 : 0;
            if (!side) continue; // you can't see this face
            int next[3] = {cell[0], cell[1], cell[2]};
            next[axis] += side;
            if (isCube(get(next[0], next[1], next[2]))) continue; // covered by another block
            const int ua = axis == 0 ? 2 : 0, va = axis == 1 ? 2 : 1;
            for (int v = 0; v < 16; v++)
                for (int u = 0; u < 16; u++) {
                    if (crack[v][u] > stage) continue;
                    int end = u + 1; // pixels side by side are drawn as one strip
                    while (end < 16 && crack[v][end] <= stage) end++;
                    float qx[4], qy[4], ahead;
                    bool ok = true;
                    for (int k = 0; k < 4 && ok; k++) {
                        float at[3] = {(float)cell[0], (float)cell[1], (float)cell[2]};
                        at[axis] += side > 0 ? 1.002f : -0.002f;
                        at[ua] += (k == 1 || k == 2 ? end : u) / 16.0f;
                        at[va] += (v + (k >= 2 ? 1 : 0)) / 16.0f;
                        ok = screen(at[0], at[1], at[2], qx[k], qy[k], ahead);
                    }
                    if (ok) {
                        C2D_DrawTriangle(qx[0], qy[0], dark, qx[1], qy[1], dark, qx[2], qy[2], dark, 0);
                        C2D_DrawTriangle(qx[0], qy[0], dark, qx[2], qy[2], dark, qx[3], qy[3], dark, 0);
                    }
                    u = end - 1;
                }
        }
    }
    static float wait = 0;
    if (cell && showBits && (wait += dt) > 0.07f) { // bits chip off the face you are hitting
        wait = 0;
        float at[3];
        for (int k = 0; k < 3; k++) at[k] = cell[k] + 0.5f + (normal[k] ? normal[k] * 0.55f : spread() * 0.4f);
        addBit(at[0], at[1], at[2], normal[0] * 1.2f + spread(), normal[1] * 1.2f + 1 + spread() * 0.5f,
               normal[2] * 1.2f + spread(), 0.4f, col);
    }
    for (Bit &b : bits) {
        if (b.life <= 0) continue;
        b.life -= dt;
        b.vy -= 12 * dt;
        const float nx = b.x + b.vx * dt, ny = b.y + b.vy * dt, nz = b.z + b.vz * dt;
        if (isCube(get((int)floorf(nx), (int)floorf(ny), (int)floorf(nz)))) b.vx = b.vy = b.vz = 0; // lands
        else b.x = nx, b.y = ny, b.z = nz;
        float px, py, ahead;
        if (!showBits || !screen(b.x, b.y, b.z, px, py, ahead)) continue;
        float size = focal * 0.09f / ahead;
        size = size < 2 ? 2 : size > 12 ? 12 : size;
        C2D_DrawRectSolid(px - size / 2, py - size / 2, 0, size, size, C2D_Color32(b.r, b.g, b.b, 255));
    }
}
}
