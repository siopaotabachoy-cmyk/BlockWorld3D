#pragma once
// Campfire: a torch standing on a log. Include after world.h has defined the bw world, sfx and dreamsky

namespace bw {
static bool isCamp(int x, int y, int z) {
    if (y < 1 || get(x, y, z) != TORCH) return false;
    const int under = get(x, y - 1, z);
    return under == WOOD || under == LOGP;
}
// flames, smoke and crackle for the campfires nearby
static void drawCamp(const DreamCam &cam, const float *eye, float sec) {
    static float last = 0;
    bool near = false;
    const int ex = (int)floorf(eye[0]), ey = (int)floorf(eye[1]), ez = (int)floorf(eye[2]);
    int shown = 0;
    for (int x = ex - 12; x <= ex + 12 && shown < 6; x++)
        for (int z = ez - 12; z <= ez + 12 && shown < 6; z++)
            for (int y = ey - 5; y <= ey + 3; y++) {
                // 1 campfire, 2 fireplace (flames only), 3 top of a chimney (smoke only)
                const int deco = decoAt(x, y, z);
                const int fire = isCamp(x, y, z) ? 1 : deco == FIREPLACE ? 2 : deco == CHIMNEY && decoAt(x, y + 1, z) != CHIMNEY ? 3 : 0;
                if (!fire) continue;
                float dx = x + 0.5f - eye[0], dy = y + (fire == 2 ? 0.3f : 0.6f) - eye[1], dz = z + 0.5f - eye[2];
                float len = sqrtf(dx * dx + dy * dy + dz * dz);
                if (len < 7 && fire != 3) near = true;
                if (len < 0.6f) continue;
                bool hidden = false; // behind a block
                for (float s = 0.3f; s < len - 0.8f && !hidden; s += 0.3f)
                    hidden = isCube(get((int)floorf(eye[0] + dx / len * s), (int)floorf(eye[1] + dy / len * s), (int)floorf(eye[2] + dz / len * s)));
                if (hidden) continue;
                shown++;
                for (int i = 0; i < 18; i++) { // the first 12 are flames, the rest smoke
                    const bool smoke = i >= 12;
                    if (fire == (smoke ? 2 : 3)) continue;
                    float age = fmodf(sec * (smoke ? 0.35f : 1.4f) + i * 0.618f, 1.0f);
                    float vx = dx + sinf(i * 2.4f + sec * 2) * (smoke ? 0.1f + age * 0.25f : 0.22f * (1 - age));
                    float vy = dy + (smoke ? 0.4f + age * 1.6f : age * 0.55f - 0.1f);
                    float vz = dz + cosf(i * 1.7f + sec * 2) * (smoke ? 0.1f : 0.22f * (1 - age));
                    float far = sqrtf(vx * vx + vy * vy + vz * vz), px, py;
                    if (!dreamProject(cam, vx / far, vy / far, vz / far, px, py)) continue;
                    float size = (smoke ? 0.1f + age * 0.2f : 0.18f * (1 - age) + 0.03f) * 230 / far;
                    u32 c = smoke ? C2D_Color32(150, 150, 155, (u8)(120 * (1 - age)))
                                  : C2D_Color32(255, (u8)(220 - age * 170), 40, (u8)(230 * (1 - age * 0.5f)));
                    C2D_DrawRectSolid(px - size / 2, py - size / 2, 0, size, size, c);
                }
            }
    if (near && (sec - last > 0.9f || sec < last)) last = sec, playSfx(SFX_FIRE);
}
}
