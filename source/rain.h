#pragma once
// Rain that falls in the world: blocks hide it and roofs stop it. Include after world.h has Vtx, get and isCube
namespace bw {
const int RAIN_MAX = 14 * 14 * 2;
static void drawRain(const float *eye, float camSin, float camCos, float sec, bool storm, C3D_Tex *tex) {
    static Vtx *v = nullptr;
    if (!v) v = (Vtx *)linearAlloc(RAIN_MAX * 6 * sizeof(Vtx));
    if (!v) return;
    const float cell = 1.4f, span = 12, len = storm ? 0.7f : 0.45f;
    const float u = (23 % 4 * 16 + 8) / 64.0f, t = 1 - (23 / 4 * 16 + 8) / 256.0f; // the white tile
    const float wx = camCos * 0.012f, wz = -camSin * 0.012f; // thin, always facing you
    int n = 0;
    int baseX = (int)floorf(eye[0] / cell) - 7, baseZ = (int)floorf(eye[2] / cell) - 7;
    for (int i = 0; i < 14; i++)
        for (int k = 0; k < 14; k++)
            for (int j = 0; j < (storm ? 2 : 1); j++) {
                // each drop belongs to a spot in the world, so walking moves you past it
                unsigned h = (unsigned)(baseX + i) * 374761393u + (unsigned)(baseZ + k) * 668265263u + j * 2246822519u;
                h = (h ^ (h >> 13)) * 1274126177u;
                h ^= h >> 16;
                float x = (baseX + i + (h & 255) / 255.0f) * cell, z = (baseZ + k + ((h >> 8) & 255) / 255.0f) * cell;
                float speed = (storm ? 17.0f : 12.0f) + (h >> 24 & 3);
                float low = eye[1] - 5, fall = fmodf(((h >> 16) & 255) / 255.0f * span - sec * speed - low, span);
                float y = low + (fall < 0 ? fall + span : fall);
                bool covered = false; // something solid above (or here): no rain
                for (int up = (int)floorf(y); up < H && !covered; up++)
                    covered = up >= 0 && isCube(get((int)floorf(x), up, (int)floorf(z)));
                if (covered) continue;
                const Vtx a = {x - wx, y, z - wz, u, t, 180, 205, 245, 0}, b = {x + wx, y, z + wz, u, t, 180, 205, 245, 0};
                Vtx c = b, d = a;
                c.y = d.y = y + len;
                v[n++] = a; v[n++] = b; v[n++] = c; v[n++] = a; v[n++] = c; v[n++] = d;
            }
    if (!n) return;
    GSPGPU_FlushDataCache(v, n * sizeof(Vtx));
    C3D_BufInfo *buffers = C3D_GetBufInfo();
    BufInfo_Init(buffers);
    BufInfo_Add(buffers, v, sizeof(Vtx), 3, 0x210);
    C3D_TexBind(0, tex);
    C3D_TexEnv *env = C3D_GetTexEnv(0);
    C3D_TexEnvInit(env);
    C3D_TexEnvSrc(env, C3D_RGB, GPU_TEXTURE0, GPU_PRIMARY_COLOR);
    C3D_TexEnvFunc(env, C3D_RGB, GPU_MODULATE);
    C3D_TexEnvSrc(env, C3D_Alpha, GPU_CONSTANT); // see-through
    C3D_TexEnvFunc(env, C3D_Alpha, GPU_REPLACE);
    C3D_TexEnvColor(env, C2D_Color32(255, 255, 255, 150));
    C3D_AlphaTest(false, GPU_ALWAYS, 0);
    C3D_DepthTest(true, GPU_GREATER, GPU_WRITE_COLOR);
    C3D_DrawArrays(GPU_TRIANGLES, 0, n);
}
}
