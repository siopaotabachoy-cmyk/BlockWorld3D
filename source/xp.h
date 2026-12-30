#pragma once
// XP: green orbs, a "ding" and levels. Include after nether.h
namespace bw {
struct Orb { float x, y, z, vx, vy, vz, age; int value; };
const int MAXORB = 48;
static Orb orbs[MAXORB];
static int xpLevel = 0, xpPoints = 0; // points toward the next level

// the same level costs as Minecraft
static int xpNeed(int level) { return level < 16 ? 2 * level + 7 : level < 31 ? 5 * level - 38 : 9 * level - 158; }
static void clearOrbs() { memset(orbs, 0, sizeof(orbs)); } // value 0 = empty

// its own sound channel, after the footsteps, so it never cuts off another sound
static void playDing() {
    const int CH = STEP_CH + 1, LEN = SFX_RATE / 5;
    static short *data = nullptr;
    static ndspWaveBuf buf;
    if (!sfxData) return; // sound could not start
    if (!data) {
        data = (short *)linearAlloc(LEN * sizeof(short));
        if (!data) return;
        for (int i = 0; i < LEN; i++) { // a small bell: two notes ringing and fading
            float t = (float)i / SFX_RATE, fade = expf(-t * 22) * (i < 40 ? i / 40.0f : 1) * (1 - (float)i / LEN);
            data[i] = (short)((sinf(t * 6.2832f * 1568) + 0.5f * sinf(t * 6.2832f * 2637)) * fade * 7000);
        }
        DSP_FlushDataCache(data, LEN * sizeof(short));
        memset(&buf, 0, sizeof(buf));
        buf.data_vaddr = data;
        buf.nsamples = LEN;
    }
    ndspChnWaveBufClear(CH);
    ndspChnReset(CH);
    ndspChnSetFormat(CH, NDSP_FORMAT_MONO_PCM16);
    ndspChnSetRate(CH, SFX_RATE * (0.85f + (rand() % 50) / 100.0f)); // a new pitch each time
    chanVol(CH, sfxVol / 3.0f);
    buf.status = NDSP_WBUF_FREE;
    ndspChnWaveBufAdd(CH, &buf);
}
// pops "total" points out at (x, y, z), split into a few orbs
static void dropXp(float x, float y, float z, int total) {
    int count = total < 1 ? 0 : total < 5 ? total : total < 30 ? 5 : 12;
    for (int i = 0; i < MAXORB && count > 0; i++) {
        Orb &o = orbs[i];
        if (o.value) continue;
        int share = total / count;
        o = {x, y, z, (rand() % 200 - 100) / 70.0f, 3 + (rand() % 100) / 50.0f, (rand() % 200 - 100) / 70.0f, 0, share};
        total -= share;
        count--;
    }
    if (count > 0) xpPoints += total; // no room for more orbs: give the rest right away
}
// moves the orbs and picks them up. p is your feet
static void updateOrbs(float dt, const float *p) {
    for (Orb &o : orbs) {
        if (!o.value) continue;
        if ((o.age += dt) > 60) { o.value = 0; continue; }
        float dx = p[0] - o.x, dy = p[1] + 0.8f - o.y, dz = p[2] - o.z;
        float far = sqrtf(dx * dx + dy * dy + dz * dz);
        if (o.age > 0.5f && far < 0.7f) { // got it
            xpPoints += o.value;
            o.value = 0;
            playDing();
            continue;
        }
        if (o.age > 0.5f && far < 8) { // fly to you
            float step = (5 + o.age * 3) * dt;
            if (step > far) step = far;
            o.x += dx / far * step; o.y += dy / far * step; o.z += dz / far * step;
            continue;
        }
        o.vy -= 14 * dt;
        float nx = o.x + o.vx * dt, ny = o.y + o.vy * dt, nz = o.z + o.vz * dt;
        if (isCube(get((int)floorf(nx), (int)floorf(o.y), (int)floorf(nz)))) { nx = o.x; nz = o.z; }
        if (isCube(get((int)floorf(nx), (int)floorf(ny - 0.15f), (int)floorf(nz)))) { ny = o.y; o.vy = o.vx = o.vz = 0; }
        o.x = nx; o.y = ny; o.z = nz;
    }
    bool up = false;
    while (xpPoints >= xpNeed(xpLevel)) { xpPoints -= xpNeed(xpLevel); xpLevel++; up = true; }
    if (up) playSfx(SFX_CRAFT); // level up!
}
// green balls on the top screen, hidden behind blocks
static void drawOrbs(const DreamCam &cam, const float *eye) {
    for (const Orb &o : orbs) {
        if (!o.value) continue;
        float d[3] = {o.x - eye[0], o.y - eye[1], o.z - eye[2]}, px, py;
        float len = sqrtf(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]);
        if (len < 0.4f) continue;
        for (float &k : d) k /= len;
        if (!dreamProject(cam, d[0], d[1], d[2], px, py)) continue;
        Hit wall = trace(eye, d, len);
        if (wall.block && isCube(wall.block) && wall.dist < len) continue;
        float r = 26 / len;
        r = r < 2 ? 2 : r > 9 ? 9 : r;
        float glow = 0.5f + 0.5f * sinf(o.age * 9);
        C2D_DrawCircleSolid(px, py, 0, r, C2D_Color32(40, 120, 20, 255));
        C2D_DrawCircleSolid(px, py, 0, r * 0.75f, C2D_Color32((u8)(110 + glow * 120), 240, 40, 255));
        C2D_DrawCircleSolid(px - r * 0.2f, py - r * 0.2f, 0, r * 0.3f, C2D_Color32(250, 255, 190, 255));
    }
}
static void saveXp(unsigned seed) {
    char path[64];
    snprintf(path, sizeof(path), "sdmc:/3ds/BlockWorld3D/w%u.xp", seed);
    if (FILE *f = fopen(path, "wb")) {
        int v[2] = {xpLevel, xpPoints};
        fwrite(v, sizeof(v), 1, f);
        fclose(f);
    }
}
static void loadXp(unsigned seed) {
    char path[64];
    snprintf(path, sizeof(path), "sdmc:/3ds/BlockWorld3D/w%u.xp", seed);
    int v[2] = {0, 0};
    if (FILE *f = fopen(path, "rb")) {
        if (fread(v, sizeof(v), 1, f) != 1) v[0] = v[1] = 0;
        fclose(f);
    }
    xpLevel = v[0];
    xpPoints = v[1];
    clearOrbs();
}
}
