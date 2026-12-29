#pragma once
// Smiley add-on: a round yellow helper that follows you and talks. It gets strange at night. Include after punchcat.h
namespace bw {
#define SMILEY_FILE "sdmc:/3ds/BlockWorld3D/smiley.on"
static int smileyState = -1; // -1 = not checked yet
static bool smileyOn() {
    if (smileyState < 0) {
        FILE *f = fopen(SMILEY_FILE, "rb");
        smileyState = f != nullptr;
        if (f) fclose(f);
    }
    return smileyState == 1;
}
static bool setSmiley(bool on) {
    if (on) {
        FILE *f = fopen(SMILEY_FILE, "wb");
        if (!f) return false;
        fclose(f);
    } else remove(SMILEY_FILE);
    smileyState = on;
    return true;
}
// face: 0 happy, 1 serious, 2 creepy grin
static C3D_Tex *smileyTex(int face) {
    static C3D_Tex tex[3];
    static bool ready[3];
    if (!ready[face]) {
        static unsigned char pix[64 * 64 * 4];
        for (int y = 0; y < 64; y++)
            for (int x = 0; x < 64; x++) {
                const float dx = x - 31.5f, dy = y - 31.5f, d = sqrtf(dx * dx + dy * dy);
                unsigned char *p = pix + (y * 64 + x) * 4;
                const float shade = 1 - 0.35f * ((dx + 10) * (dx + 10) + (dy + 12) * (dy + 12)) / 2600;
                int r = (int)(245 * shade), g = (int)(220 * shade), b = (int)(30 * shade);
                bool eye = (fabsf(dx) - 9) * (fabsf(dx) - 9) / 12 + (dy + 9) * (dy + 9) / 36 < 1;
                if (face == 1 && dy < -10) eye = false; // heavy lids
                bool mouth = false;
                if (face == 1) mouth = fabsf(dx) < 20 && fabsf(dy - 12 - dx / 12) < 1.5f;
                else {
                    const float curve = 19 - dx * dx / 45, thick = face == 2 ? 6 - dx * dx / 90 : 1.6f;
                    mouth = fabsf(dx) < 21 && fabsf(dy - curve) < thick;
                    if (face == 2 && mouth && fabsf(dy - curve) < thick - 1.5f && x % 4) r = g = b = 240, mouth = false; // teeth
                }
                if (eye || mouth) r = g = b = 15;
                p[0] = r; p[1] = g; p[2] = b; p[3] = d < 31 ? 255 : 0;
            }
        ready[face] = petTexture(&tex[face], pix, 64);
    }
    return ready[face] ? &tex[face] : nullptr;
}
static float smileyAt[3];
static float smileyTalk = 0; // seconds until the next line
static int smileyFace = 0;
// rolls along after you. message is the game's message line (48 characters)
static void updateSmiley(float dt, const float *p, float yaw, bool night, char *message) {
    const float tx = p[0] + sinf(yaw + 0.5f) * 2, tz = p[2] + cosf(yaw + 0.5f) * 2;
    const float gap = hypotf(tx - smileyAt[0], tz - smileyAt[2]);
    if (gap > 12) { smileyAt[0] = tx; smileyAt[1] = p[1]; smileyAt[2] = tz; }
    else if (gap > 0.8f) {
        const float k = dt * 2 < 1 ? dt * 2 : 1;
        smileyAt[0] += (tx - smileyAt[0]) * k;
        smileyAt[2] += (tz - smileyAt[2]) * k;
    }
    int y = (int)floorf(p[1] + 1.5f); // rest on the ground near your height
    while (y > 0 && !isCube(get((int)floorf(smileyAt[0]), y - 1, (int)floorf(smileyAt[2])))) y--;
    smileyAt[1] += (y - smileyAt[1]) * (dt * 6 < 1 ? dt * 6 : 1);
    smileyTalk -= dt;
    if (smileyTalk > 0) return;
    static const char *day[] = {"Smiley: Hi! I'm your helper friend.", "Smiley: Ask me anything. Or don't!",
                                "Smiley: Nice blocks you have.", "Smiley: I'll stay right beside you."};
    static const char *dark[] = {"Smiley: It's dark. Don't look away.", "Smiley: I know where you sleep.",
                                 "Smiley: Why are you walking away?", "Smiley: Something tall is out there."};
    static int line = 0;
    smileyFace = !night ? 0 : line % 2 ? 2 : 1;
    snprintf(message, 48, "%s", night ? dark[line % 4] : day[line % 4]);
    line++;
    smileyTalk = 18;
}
// draws the ball facing the camera. leaves the buffer and texture for the caller to put back
static void drawSmiley(C3D_BufInfo *buffers, float camYaw, bool night) {
    static Vtx *v = nullptr;
    if (!v) v = (Vtx *)linearAlloc(12 * sizeof(Vtx));
    C3D_Tex *tex = v ? smileyTex(smileyFace) : nullptr;
    if (!tex) return;
    const float half = 0.4f, rx = cosf(camYaw) * half, rz = -sinf(camYaw) * half;
    const float low = smileyAt[1], high = low + half * 2;
    const u8 light = night ? 150 : 255;
    const Vtx a = {smileyAt[0] - rx, low, smileyAt[2] - rz, 0, 0, light, light, light, 0}, b = {smileyAt[0] + rx, low, smileyAt[2] + rz, 1, 0, light, light, light, 0},
              c = {smileyAt[0] + rx, high, smileyAt[2] + rz, 1, 1, light, light, light, 0}, d = {smileyAt[0] - rx, high, smileyAt[2] - rz, 0, 1, light, light, light, 0};
    const Vtx q[12] = {a, b, c, a, c, d, a, c, b, a, d, c};
    memcpy(v, q, sizeof(q));
    GSPGPU_FlushDataCache(v, sizeof(q));
    BufInfo_Init(buffers);
    BufInfo_Add(buffers, v, sizeof(Vtx), 3, 0x210);
    C3D_SetBufInfo(buffers);
    C3D_TexBind(0, tex);
    C3D_DrawArrays(GPU_TRIANGLES, 0, 12);
}
}
