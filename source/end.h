#pragma once
// The End and the Ender Dragon. Include after nether.h
// The End is never saved: your world is set aside while you fight and put back when you leave.
namespace bw {
static Block endKeep[W][H][D];
static unsigned char endKeepOff[W][H][D]; // the world you came from
static float endHome[3];                                    // where you stood there
const int DRAGON_HP = 100;
const float DRAGON_SIZE = 1.6f; // how big it is drawn
struct Dragon { float x, y, z, yaw, angle, clock, cool, hurt, flap, heal; int hp; bool swoop; float tx, ty, tz; };
static Dragon dragon;
const int CRYSTALS = 6;
static bool crystal[CRYSTALS];         // still standing?
static float crystalAt[CRYSTALS][3];   // the middle of each one
static float crystalSpin = 0;

static int endCrystals() {
    int n = 0;
    for (bool b : crystal) n += b;
    return n;
}
static void generateEnd() { // a floating island with six pillars, writes into map
    memset(map, 0, sizeof(map));
    memset(off, 0, sizeof(off));
    for (int x = 0; x < W; x++)
        for (int z = 0; z < D; z++) {
            float far = sqrtf((x - W / 2.0f) * (x - W / 2.0f) + (z - D / 2.0f) * (z - D / 2.0f));
            if (far > 26) continue;
            int depth = 1 + (int)((26 - far) * 0.25f);
            for (int y = 8; y > 8 - depth && y > 0; y--) map[x][y][z] = NEWBLOCK + 2; // sandstone as end stone
        }
    for (int i = 0; i < CRYSTALS; i++) { // round obsidian towers, each a different height
        float a = i * 6.2832f / CRYSTALS; // leaves a gap in front of where you arrive
        int x = W / 2 + (int)(cosf(a) * 15), z = D / 2 + (int)(sinf(a) * 15), top = 12 + (i * 5) % 6;
        for (int y = 9; y <= top; y++)
            for (int dx = -2; dx <= 2; dx++)
                for (int dz = -2; dz <= 2; dz++)
                    if (dx * dx + dz * dz <= 5 && !(abs(dx) == 2 && abs(dz) == 1 && y == top)) map[x + dx][y][z + dz] = OBSIDIAN;
        map[x][top + 1][z] = NEWBLOCK; // the stone base under the crystal
        crystal[i] = true;
        crystalAt[i][0] = x + 0.5f; crystalAt[i][1] = top + 3.1f; crystalAt[i][2] = z + 0.5f;
    }
}
static void enterEnd(float *p, float &yaw) {
    memcpy(endHome, p, sizeof(endHome));
    memcpy(endKeep, map, sizeof(map));
    memcpy(endKeepOff, off, sizeof(off));
    generateEnd();
    inNether = inEnd = true; // inNether keeps pets, boats, rails and weather out
    p[0] = W / 2 + 0.5f; p[1] = 9.01f; p[2] = D / 2 + 20.5f;
    yaw = 3.14159f; // face the middle
    dragon = {W / 2.0f, 17, D / 2.0f - 16, 0, -1.5708f, 7, 2, 0, 0, 0, DRAGON_HP, false, 0, 0, 0};
}
static void leaveEnd(float *p) {
    if (!inEnd) return;
    memcpy(map, endKeep, sizeof(map));
    memcpy(off, endKeepOff, sizeof(off));
    memcpy(p, endHome, sizeof(endHome));
    inNether = inEnd = false;
}
static void openExit() { // a lit portal in the middle of the island
    const int x = W / 2, z = D / 2, y = 9;
    for (int i = -1; i <= 2; i++)
        for (int j = -1; j <= 3; j++)
            off[x + i][y + j][z] = 0, map[x + i][y + j][z] = i == -1 || i == 2 || j == -1 || j == 3 ? OBSIDIAN : PORTAL;
}
// moves the dragon and returns how much it hurt you. diff 0 = harmless
static int updateDragon(float dt, const float *p, int diff) {
    Dragon &g = dragon;
    if (g.hp <= 0) return 0;
    if (g.cool > 0) g.cool -= dt;
    if (g.hurt > 0) g.hurt -= dt;
    g.flap += dt * 5;
    crystalSpin += dt;
    if ((g.heal += dt) >= 3) { // the crystals heal it
        g.heal = 0;
        g.hp += endCrystals();
        if (g.hp > DRAGON_HP) g.hp = DRAGON_HP;
    }
    if ((g.clock -= dt) <= 0) {
        g.swoop = !g.swoop;
        g.clock = g.swoop ? 5 : 8;
        g.tx = p[0]; g.ty = p[1] + 0.3f; g.tz = p[2]; // dive at where you are now, so you can dodge
    }
    float tx = g.tx, ty = g.ty, tz = g.tz;
    if (!g.swoop) {
        g.angle += dt * 0.45f;
        tx = W / 2 + cosf(g.angle) * 16; ty = 19.5f; tz = D / 2 + sinf(g.angle) * 16;
    }
    float dx = tx - g.x, dy = ty - g.y, dz = tz - g.z, len = sqrtf(dx * dx + dy * dy + dz * dz);
    float step = (g.swoop ? 9 : 8) * dt;
    if (len > 0.4f) {
        if (step > len) step = len;
        g.x += dx / len * step; g.y += dy / len * step; g.z += dz / len * step;
        if (dx * dx + dz * dz > 0.3f) g.yaw = atan2f(dx, dz);
    }
    float px = p[0] - g.x, py = p[1] - g.y, pz = p[2] - g.z;
    if (diff && g.cool <= 0 && px * px + py * py + pz * pz < 10) {
        g.cool = 2.5f;
        return 2 + diff * 2;
    }
    return 0;
}
// is a crystal or the dragon in your crosshair? takes the hit if so.
// 1 = hit the dragon, 2 = that was the last hit, 3 = broke a crystal
static int hitDragon(const float *eye, const float *aim, int power) {
    Dragon &g = dragon;
    if (g.hp <= 0) return 0;
    for (float t = 0.3f; t < 20; t += 0.25f) { // crystals can be shot from far away
        float at[3] = {eye[0] + aim[0] * t, eye[1] + aim[1] * t, eye[2] + aim[2] * t};
        for (int i = 0; i < CRYSTALS; i++) {
            float x = at[0] - crystalAt[i][0], y = at[1] - crystalAt[i][1], z = at[2] - crystalAt[i][2];
            if (!crystal[i] || x * x + y * y + z * z > 1.4f) continue;
            crystal[i] = false;
            return 3;
        }
        if (isCube(get((int)floorf(at[0]), (int)floorf(at[1]), (int)floorf(at[2])))) break;
    }
    for (float t = 0.3f; t < 6; t += 0.2f) {
        float x = eye[0] + aim[0] * t - g.x, y = eye[1] + aim[1] * t - (g.y + 1.2f), z = eye[2] + aim[2] * t - g.z;
        float hx = x - sinf(g.yaw) * 5, hy = y - 1, hz = z - cosf(g.yaw) * 5; // the head
        if (x * x + y * y + z * z > 6 && hx * hx + hy * hy + hz * hz > 2) continue;
        g.hp -= power;
        g.hurt = 0.25f;
        if (g.hp > 0) return 1;
        openExit();
        return 2;
    }
    return 0;
}
// the dragon's blocky body, drawn like the mobs (tile 23 is the plain white one)
// one box turned around (cx, cy, cz): first tipped, then spun
static void endBox(Vtx *v, int &n, float cx, float cy, float cz, float spin, float tip,
                   float x0, float y0, float z0, float x1, float y1, float z1, int r, int g, int b) {
    const float lo[3] = {x0, y0, z0}, hi[3] = {x1, y1, z1};
    const int uv[6][2] = {{0, 0}, {1, 0}, {1, 1}, {0, 0}, {1, 1}, {0, 1}};
    const float s = sinf(spin), c = cosf(spin), ts = sinf(tip), tc = cosf(tip);
    for (int f = 0; f < 6; f++) {
        int axis = f / 2, a1 = (axis + 1) % 3, a2 = (axis + 2) % 3;
        int light = axis == 1 ? 255 : axis == 0 ? 225 : 195;
        for (int q = 0; q < 6; q++) {
            float pt[3];
            pt[axis] = (f & 1) ? hi[axis] : lo[axis];
            pt[a1] = uv[q][0] ? hi[a1] : lo[a1];
            pt[a2] = uv[q][1] ? hi[a2] : lo[a2];
            float y = pt[1] * tc - pt[2] * ts, z = pt[1] * ts + pt[2] * tc;
            v[n++] = {cx + pt[0] * c + z * s, cy + y, cz - pt[0] * s + z * c,
                      (23 % 4 * 16 + 0.01f + uv[q][0] * 15.98f) / 64, 1 - (23 / 4 * 16 + 0.01f + uv[q][1] * 15.98f) / 512,
                      (u8)(light * r / 255), (u8)(light * g / 255), (u8)(light * b / 255), 255}; // 255 = glows
        }
    }
}
// the twelve edges of a glass cube, k = half its size
static void endFrame(Vtx *v, int &n, const float *at, float cy, float spin, float tip, float k) {
    const float t = 0.07f;
    for (int i = -1; i <= 1; i += 2)
        for (int j = -1; j <= 1; j += 2) {
            float a = i * k, b = j * k;
            endBox(v, n, at[0], cy, at[2], spin, tip, -k, a - t, b - t, k, a + t, b + t, 214, 226, 255);
            endBox(v, n, at[0], cy, at[2], spin, tip, a - t, -k, b - t, a + t, k, b + t, 214, 226, 255);
            endBox(v, n, at[0], cy, at[2], spin, tip, a - t, b - t, -k, a + t, b + t, k, 214, 226, 255);
        }
}
static void crystalMesh(Vtx *v, int &n) {
    for (int i = 0; i < CRYSTALS; i++) {
        if (!crystal[i]) continue;
        const float *at = crystalAt[i];
        float spin = crystalSpin * 1.4f + i, cy = at[1] + sinf(crystalSpin * 2 + i) * 0.25f; // bobbing
        endBox(v, n, at[0], cy, at[2], -spin * 1.6f, 0.62f, -0.3f, -0.3f, -0.3f, 0.3f, 0.3f, 0.3f, 236, 92, 230);
        endFrame(v, n, at, cy, spin, 0.62f, 0.52f);
        endFrame(v, n, at, cy, -spin * 0.7f, -0.62f, 0.8f);
        if (dragon.hp > 0 && dragon.hp < DRAGON_HP) { // healing: a beam of beads to the dragon
            float dx = dragon.x - at[0], dy = dragon.y + 1 - cy, dz = dragon.z - at[2];
            if (dx * dx + dy * dy + dz * dz < 400)
                for (int k = 1; k < 12; k++) {
                    float f = (k + fmodf(crystalSpin * 2, 1.0f)) / 12;
                    endBox(v, n, at[0] + dx * f, cy + dy * f, at[2] + dz * f, spin, 0.6f, -0.1f, -0.1f, -0.1f, 0.1f, 0.1f, 0.1f, 250, 190, 255);
                }
        }
    }
}
static int dragonMesh(Vtx *v) {
    int n = 0;
    crystalMesh(v, n);
    if (dragon.hp <= 0) return n;
    const Dragon &g = dragon;
    const float s = sinf(g.yaw), c = cosf(g.yaw), flap = sinf(g.flap) * 0.9f;
    auto box = [&](float x0, float y0, float z0, float x1, float y1, float z1, int r, int gr, int b, float lift = 0) {
        const float lo[3] = {x0, y0, z0}, hi[3] = {x1, y1, z1};
        const int uv[6][2] = {{0, 0}, {1, 0}, {1, 1}, {0, 0}, {1, 1}, {0, 1}};
        for (int f = 0; f < 6; f++) {
            int axis = f / 2, a1 = (axis + 1) % 3, a2 = (axis + 2) % 3;
            int light = axis == 1 ? (f & 1 ? 255 : 140) : axis == 0 ? 205 : 175;
            for (int q = 0; q < 6; q++) {
                float pt[3];
                pt[axis] = (f & 1) ? hi[axis] : lo[axis];
                pt[a1] = uv[q][0] ? hi[a1] : lo[a1];
                pt[a2] = uv[q][1] ? hi[a2] : lo[a2];
                pt[1] += fabsf(pt[0]) * flap * lift; // wing tips move the most
                int red = g.hurt > 0 ? 255 : light * r / 255;
                for (float &k : pt) k *= DRAGON_SIZE;
                v[n++] = {g.x + pt[0] * c + pt[2] * s, g.y + pt[1], g.z - pt[0] * s + pt[2] * c,
                          (23 % 4 * 16 + 0.01f + uv[q][0] * 15.98f) / 64, 1 - (23 / 4 * 16 + 0.01f + uv[q][1] * 15.98f) / 512,
                          (u8)red, (u8)(light * gr / 255), (u8)(light * b / 255), 0};
            }
        }
    };
    box(-0.8f, 0, -1.3f, 0.8f, 1.3f, 1.1f, 38, 32, 46);
    box(-0.55f, -0.12f, -1.1f, 0.55f, 0, 0.9f, 72, 62, 84);
    box(-0.45f, 0.45f, 1.1f, 0.45f, 1.25f, 1.7f, 38, 32, 46);
    box(-0.38f, 0.65f, 1.7f, 0.38f, 1.4f, 2.3f, 38, 32, 46);
    box(-0.34f, 0.85f, 2.3f, 0.34f, 1.55f, 2.8f, 38, 32, 46);
    box(-0.65f, 0.95f, 2.8f, 0.65f, 1.95f, 3.7f, 38, 32, 46);
    box(-0.45f, 1.05f, 3.7f, 0.45f, 1.5f, 4.5f, 38, 32, 46);
    box(-0.42f, 0.75f, 3.6f, 0.42f, 0.98f, 4.35f, 26, 22, 32);
    box(-0.55f, 1.5f, 3.7f, -0.2f, 1.75f, 3.73f, 225, 80, 255);
    box(0.2f, 1.5f, 3.7f, 0.55f, 1.75f, 3.73f, 225, 80, 255);
    box(-0.55f, 1.95f, 2.85f, -0.3f, 2.3f, 3.15f, 205, 200, 210);
    box(-0.51f, 2.3f, 2.6f, -0.35f, 2.55f, 2.9f, 205, 200, 210);
    box(0.3f, 1.95f, 2.85f, 0.55f, 2.3f, 3.15f, 205, 200, 210);
    box(0.34f, 2.3f, 2.6f, 0.5f, 2.55f, 2.9f, 205, 200, 210);
    box(-0.35f, 1.5f, 4.3f, -0.2f, 1.62f, 4.5f, 26, 22, 32);
    box(0.2f, 1.5f, 4.3f, 0.35f, 1.62f, 4.5f, 26, 22, 32);
    box(-0.42f, 0.35f, -2.05f, 0.42f, 1.064f, -1.3f, 38, 32, 46);
    box(-0.07f, 1.064f, -1.85f, 0.07f, 1.314f, -1.5f, 150, 140, 166);
    box(-0.35f, 0.39f, -2.8f, 0.35f, 0.985f, -2.05f, 38, 32, 46);
    box(-0.07f, 0.985f, -2.6f, 0.07f, 1.235f, -2.25f, 150, 140, 166);
    box(-0.28f, 0.43f, -3.55f, 0.28f, 0.906f, -2.8f, 38, 32, 46);
    box(-0.07f, 0.906f, -3.35f, 0.07f, 1.156f, -3.0f, 150, 140, 166);
    box(-0.21f, 0.47f, -4.3f, 0.21f, 0.827f, -3.55f, 38, 32, 46);
    box(-0.07f, 0.827f, -4.1f, 0.07f, 1.077f, -3.75f, 150, 140, 166);
    box(-0.14f, 0.51f, -5.05f, 0.14f, 0.748f, -4.3f, 38, 32, 46);
    box(-0.07f, 0.748f, -4.85f, 0.07f, 0.998f, -4.5f, 150, 140, 166);
    box(-0.09f, 1.3f, -1.0f, 0.09f, 1.65f, -0.7f, 150, 140, 166);
    box(-0.09f, 1.3f, -0.4f, 0.09f, 1.65f, -0.1f, 150, 140, 166);
    box(-0.09f, 1.3f, 0.2f, 0.09f, 1.65f, 0.5f, 150, 140, 166);
    box(-0.09f, 1.3f, 0.8f, 0.09f, 1.65f, 1.1f, 150, 140, 166);
    box(-0.07f, 1.25f, 1.25f, 0.07f, 1.55f, 1.5f, 150, 140, 166);
    box(-0.07f, 1.4125f, 1.9f, 0.07f, 1.7125f, 2.15f, 150, 140, 166);
    box(-0.07f, 1.55f, 2.45f, 0.07f, 1.85f, 2.7f, 150, 140, 166);
    box(-0.85f, -0.6f, -1.0f, -0.5f, 0.25f, -0.55f, 26, 22, 32);
    box(-0.87f, -0.78f, -1.0f, -0.48f, -0.6f, -0.3f, 92, 82, 108);
    box(-0.85f, -0.6f, 0.55f, -0.5f, 0.25f, 1.0f, 26, 22, 32);
    box(-0.87f, -0.78f, 0.55f, -0.48f, -0.6f, 1.25f, 92, 82, 108);
    box(0.5f, -0.6f, -1.0f, 0.85f, 0.25f, -0.55f, 26, 22, 32);
    box(0.48f, -0.78f, -1.0f, 0.87f, -0.6f, -0.3f, 92, 82, 108);
    box(0.5f, -0.6f, 0.55f, 0.85f, 0.25f, 1.0f, 26, 22, 32);
    box(0.48f, -0.78f, 0.55f, 0.87f, -0.6f, 1.25f, 92, 82, 108);
    box(-2.6f, 0.98f, 0.3f, -0.8f, 1.2f, 0.6f, 92, 82, 108, 0.3f);
    box(-4.6f, 0.99f, 0.15f, -2.6f, 1.15f, 0.4f, 92, 82, 108, 0.3f);
    box(-2.6f, 1.04f, -1.4f, -0.8f, 1.1f, 0.3f, 78, 48, 104, 0.3f);
    box(-3.6f, 1.04f, -1.15f, -2.6f, 1.1f, 0.15f, 78, 48, 104, 0.3f);
    box(-4.6f, 1.04f, -0.8f, -3.6f, 1.1f, 0.15f, 78, 48, 104, 0.3f);
    box(-1.72f, 1.02f, -1.4f, -1.6f, 1.13f, 0.3f, 92, 82, 108, 0.3f);
    box(-2.72f, 1.02f, -1.4f, -2.6f, 1.13f, 0.3f, 92, 82, 108, 0.3f);
    box(-3.72f, 1.02f, -1.15f, -3.6f, 1.13f, 0.3f, 92, 82, 108, 0.3f);
    box(0.8f, 0.98f, 0.3f, 2.6f, 1.2f, 0.6f, 92, 82, 108, 0.3f);
    box(2.6f, 0.99f, 0.15f, 4.6f, 1.15f, 0.4f, 92, 82, 108, 0.3f);
    box(0.8f, 1.04f, -1.4f, 2.6f, 1.1f, 0.3f, 78, 48, 104, 0.3f);
    box(2.6f, 1.04f, -1.15f, 3.6f, 1.1f, 0.15f, 78, 48, 104, 0.3f);
    box(3.6f, 1.04f, -0.8f, 4.6f, 1.1f, 0.15f, 78, 48, 104, 0.3f);
    box(1.6f, 1.02f, -1.4f, 1.72f, 1.13f, 0.3f, 92, 82, 108, 0.3f);
    box(2.6f, 1.02f, -1.4f, 2.72f, 1.13f, 0.3f, 92, 82, 108, 0.3f);
    box(3.6f, 1.02f, -1.15f, 3.72f, 1.13f, 0.3f, 92, 82, 108, 0.3f);
    return n;
}
}
