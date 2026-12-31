#pragma once
// Minecraft-style fireworks you launch yourself. Include after world.h has Vtx and playSfx
namespace bw {
struct Rocket { bool on, burst; float x, y, z, t, top; int shape, color; unsigned seed; };
const int FW_MAX = 4, FW_SPARKS = 140, FW_VERTS = FW_MAX * FW_SPARKS * 30;
static float fwRand(unsigned &s) { s = s * 1103515245u + 12345u; return ((s >> 16) & 1023) / 1023.0f; }

static Rocket fwRockets[FW_MAX] = {};
static bool fwTrail = false; // sparkles behind you while a rocket pushes the elytra
static float fwTrailAt[3], fwTrailYaw;

// sends one up from (x, y, z). if all are busy, nothing happens
static void launchFirework(float x, float y, float z) {
    for (Rocket &k : fwRockets) {
        if (k.on) continue;
        k = {true, false, x, y, z, 0, y + 10 + rand() % 5, rand() % 4, rand() % 6, (unsigned)rand()};
        playSfx(SFX_PLACE);
        return;
    }
}

static void drawFireworks(float camSin, float camCos, float dt, C3D_Tex *tex) {
    static Vtx *v = nullptr;
    if (!v) v = (Vtx *)linearAlloc(FW_VERTS * sizeof(Vtx));
    if (!v) return;
    static const u8 colors[6][3] = {{255, 60, 60}, {80, 255, 90}, {80, 150, 255}, {255, 220, 60}, {255, 90, 220}, {90, 255, 240}};
    const float u = (23 % 4 * 16 + 8) / 64.0f, tv = 1 - (23 / 4 * 16 + 8) / 512.0f; // the white tile
    int n = 0;
    // one square, moved (ox, oy) across the screen from a point
    auto pixel = [&](float x, float y, float z, float ox, float oy, float h, const u8 *c) {
        if (n + 6 > FW_VERTS) return;
        x += camCos * ox, y += oy, z -= camSin * ox;
        const float wx = camCos * h, wz = -camSin * h;
        const Vtx a = {x - wx, y - h, z - wz, u, tv, c[0], c[1], c[2], 255}; // alpha 255 = glows in the dark
        const Vtx b = {x + wx, y - h, z + wz, u, tv, c[0], c[1], c[2], 255};
        Vtx e = b, d = a;
        e.y = d.y = y + h;
        v[n++] = a; v[n++] = b; v[n++] = e; v[n++] = a; v[n++] = e; v[n++] = d;
    };
    // a pixel "x": the middle and four corners
    auto spark = [&](float x, float y, float z, float s, const u8 *c) {
        const float h = s / 3, o = h * 2;
        pixel(x, y, z, 0, 0, h, c);
        pixel(x, y, z, -o, -o, h, c); pixel(x, y, z, o, -o, h, c);
        pixel(x, y, z, -o, o, h, c); pixel(x, y, z, o, o, h, c);
    };
    // our own little striped rocket: g gold, r red, w white, s stick
    static const char *rocket[9] = {"..g..", ".ggg.", ".rrr.", ".www.", ".rrr.", ".www.", ".rrr.", "..s..", "..s.."};
    static const u8 white[3] = {255, 250, 220}, orange[3] = {255, 170, 60}, red[3] = {205, 40, 45}, stick[3] = {110, 70, 40};
    for (Rocket &k : fwRockets) {
        if (!k.on) continue;
        k.t += dt;
        if (!k.burst) {
            k.y += 11 * dt;
            for (int row = 0; row < 9; row++)
                for (int col = 0; col < 5; col++) {
                    const char c = rocket[row][col];
                    if (c != '.') pixel(k.x, k.y, k.z, (col - 2) * 0.16f, (4 - row) * 0.16f, 0.08f, c == 'g' ? orange : c == 'r' ? red : c == 'w' ? white : stick);
                }
            for (int i = 1; i < 6; i++) spark(k.x, k.y - 0.7f - i * 0.35f, k.z, 0.14f - i * 0.018f, i & 1 ? orange : white);
            if (k.y >= k.top) { k.burst = true; k.t = 0; playSfx(SFX_FIREWORK); }
            continue;
        }
        if (k.t > 2.4f) { k.on = false; continue; }
        unsigned s = k.seed;
        const float spread = (1 - expf(-2.5f * k.t)) * 4.2f, drop = 0.9f * k.t * k.t; // fast, then drifts down
        for (int i = 0; i < FW_SPARKS; i++) {
            float a = fwRand(s) * 6.2831853f, h = fwRand(s) * 2 - 1, flicker = fwRand(s);
            if (k.t > 1.5f && sinf(k.t * 30 + flicker * 20) < 0) continue; // twinkle at the end
            float dx, dy, dz;
            const bool inner = i % 3 == 0; // a smaller, packed core in the middle of the big ball
            if (k.shape == 0 || k.shape == 3) { // ball; shape 3 has two layers
                float w = sqrtf(1 - h * h);
                dx = cosf(a) * w, dy = h, dz = sinf(a) * w;
                const float m = k.shape == 3 && inner ? 0.45f : 0.75f + flicker * 0.35f;
                dx *= m, dy *= m, dz *= m;
            } else { // flat shapes that face you: star or ring
                float p = (float)i / FW_SPARKS * 6.2831853f, m = inner ? 0.55f : 1;
                if (k.shape == 1) { // five points
                    float part = fmodf(p, 1.2566371f) / 1.2566371f;
                    m *= 0.45f + 0.75f * fabsf(part - 0.5f) * 2;
                }
                dx = sinf(p) * m * camCos, dy = cosf(p) * m, dz = -sinf(p) * m * camSin;
            }
            spark(k.x + dx * spread, k.y + dy * spread - drop, k.z + dz * spread,
                  0.3f * (1 - k.t / 3) * (0.6f + flicker * 0.6f), k.t < 0.12f ? white : colors[k.color]);
        }
    }
    if (fwTrail) {
        static float t = 0;
        t += dt;
        static const u8 pink[3] = {255, 100, 150}, pale[3] = {255, 240, 170};
        for (int i = 0; i < 14; i++) {
            const float d = fmodf(i * 0.2f + t * 5, 2.8f) + 0.3f, wob = sinf(i * 2.4f + t * 9) * d * 0.12f;
            pixel(fwTrailAt[0] - sinf(fwTrailYaw) * d + cosf(fwTrailYaw) * wob, fwTrailAt[1] - d * 0.15f,
                  fwTrailAt[2] - cosf(fwTrailYaw) * d - sinf(fwTrailYaw) * wob, 0, 0, 0.06f,
                  i % 4 == 0 ? pink : i % 4 == 1 ? orange : i % 4 == 2 ? pale : white);
        }
    }
    if (!n) return;
    GSPGPU_FlushDataCache(v, n * sizeof(Vtx));
    C3D_BufInfo *buffers = C3D_GetBufInfo();
    BufInfo_Init(buffers);
    BufInfo_Add(buffers, v, sizeof(Vtx), 3, 0x210);
    C3D_TexBind(0, tex);
    C3D_TexEnv *env = C3D_GetTexEnv(0);
    C3D_TexEnvInit(env);
    C3D_TexEnvSrc(env, C3D_Both, GPU_TEXTURE0, GPU_PRIMARY_COLOR);
    C3D_TexEnvFunc(env, C3D_Both, GPU_MODULATE);
    C3D_FogGasMode(GPU_NO_FOG, GPU_PLAIN_DENSITY, false);
    C3D_AlphaTest(false, GPU_ALWAYS, 0);
    C3D_DepthTest(true, GPU_GREATER, GPU_WRITE_ALL);
    C3D_DrawArrays(GPU_TRIANGLES, 0, n);
}
}
