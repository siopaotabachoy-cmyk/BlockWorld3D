#pragma once
// The Shadow in Nightmare: it shows up, walks to you through anything, then jumpscares you. Include after guns.h
#include "shadowface.h"

namespace bw {
#define SHADOW_ON_FILE "sdmc:/3ds/BlockWorld3D/shadow.on"
#define SHADOW_OWN_FILE "sdmc:/3ds/BlockWorld3D/shadow.own"
static int shadowState = -1;
static struct { bool here; float x, y, z, wait, scare; int hits; } shadowMan = {false, 0, 0, 0, 10, 0, 0};
static bool shadowOn() {
    if (shadowState < 0) shadowState = fileThere(SHADOW_ON_FILE);
    return shadowState == 1;
}
static bool setShadow(bool on) {
    if (!setFile(SHADOW_ON_FILE, on) && on) return false;
    shadowState = on;
    shadowMan.here = false;
    shadowMan.scare = 0;
    shadowMan.wait = 10;
    return true;
}
// p is your feet. returns the damage it does
static int updateShadow(float dt, const float *p, bool safe, char *msg, size_t n) {
    if (!shadowOn()) return 0;
    if (!shadowMan.here) {
        if ((shadowMan.wait -= dt) > 0) return 0;
        const float a = (rand() % 628) / 100.0f;
        shadowMan.here = true;
        shadowMan.hits = 0;
        shadowMan.x = p[0] + sinf(a) * 14;
        shadowMan.z = p[2] + cosf(a) * 14;
        shadowMan.y = p[1];
        snprintf(msg, n, "Something is watching you...");
        playSfx(SFX_THUNDER);
        return 0;
    }
    const float dx = p[0] - shadowMan.x, dz = p[2] - shadowMan.z, far = sqrtf(dx * dx + dz * dz);
    if (far > 30) { shadowMan.here = false; shadowMan.wait = 30; return 0; } // you got away
    shadowMan.y += (p[1] - shadowMan.y) * (dt < 1 ? dt : 1);
    if (far > 1.2f) {
        shadowMan.x += dx / far * 1.6f * dt;
        shadowMan.z += dz / far * 1.6f * dt;
        return 0;
    }
    shadowMan.here = false;
    shadowMan.wait = 45;
    shadowMan.scare = 1.8f;
    snprintf(msg, n, "RUNNNNN");
    playSfx(SFX_THUNDER);
    return safe ? 0 : 6;
}
// three shots send it away
static bool shootShadow(const float *eye, const float *aim, char *msg, size_t n) {
    if (!shadowMan.here) return false;
    const float d[3] = {shadowMan.x - eye[0], shadowMan.y + 1.8f - eye[1], shadowMan.z - eye[2]};
    const float len = sqrtf(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]);
    if (len > 20 || len < 0.1f || (d[0] * aim[0] + d[1] * aim[1] + d[2] * aim[2]) / len < 0.96f) return false;
    if (++shadowMan.hits >= 3) {
        shadowMan.here = false;
        shadowMan.wait = 60;
        snprintf(msg, n, "The Shadow is gone... for now");
    } else snprintf(msg, n, "It felt that!");
    return true;
}
static void shadowHead(float x, float y, float h) { // x is the middle, y the top
    static C3D_Tex tex;
    static int made = 0;
    static const Tex3DS_SubTexture part = {128, 189, 0, 1, 1, 1 - 189 / 256.0f};
    if (!made) {
        made = C3D_TexInit(&tex, 128, 256, GPU_RGBA5551) ? 1 : -1;
        if (made > 0) {
            u16 *out = (u16 *)tex.data;
            for (int r = 0; r < 189; r++)
                for (int c = 0; c < 128; c++) {
                    int m = 0;
                    for (int b = 0; b < 3; b++) m |= ((c >> b) & 1) << (2 * b) | ((r >> b) & 1) << (2 * b + 1);
                    out[((r / 8) * 16 + c / 8) * 64 + m] = shadowFaceArt[r * 128 + c];
                }
            C3D_TexFlush(&tex);
        }
    }
    if (made < 0) return;
    C2D_Image img = {&tex, &part};
    C2D_DrawImageAt(img, x - h * 64 / 189, y, 0, nullptr, h / 189, h / 189);
}
static void shadowEye(float x, float y, float r) {
    C2D_DrawEllipseSolid(x - r, y - r * 0.6f, 0, r * 2, r * 1.2f, C2D_Color32(210, 210, 210, 255));
    C2D_DrawCircleSolid(x, y, 0, r * 0.5f, C2D_Color32(0, 0, 0, 255));
}
static void drawShadow(float dt, const DreamCam &cam, const float *eye) {
    if (!shadowOn()) return;
    const u32 black = C2D_Color32(5, 5, 8, 255);
    if (shadowMan.scare > 0) { // the TV jumpscare
        shadowMan.scare -= dt;
        for (int y = 0; y < 240; y += 10)
            for (int x = 0; x < 400; x += 10) {
                const u8 g = (u8)(rand() % 256);
                C2D_DrawRectSolid(x, y, 0, 10, 10, C2D_Color32(g, g, g, 255));
            }
        const float jx = rand() % 9 - 4, jy = rand() % 9 - 4;
        shadowHead(200 + jx, 4 + jy, 232);
        shadowEye(60, 70, 24); shadowEye(75, 180, 34); shadowEye(330, 60, 22); shadowEye(320, 150, 36);
        return;
    }
    if (!shadowMan.here) return;
    float d[3] = {shadowMan.x - eye[0], shadowMan.y + 1.5f - eye[1], shadowMan.z - eye[2]}, px, py;
    const float len = sqrtf(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]);
    if (len < 0.5f) return;
    for (float &k : d) k /= len;
    if (!dreamProject(cam, d[0], d[1], d[2], px, py)) return;
    const Hit wall = trace(eye, d, len);
    if (wall.block && isCube(wall.block) && wall.dist < len) return;
    float u = 230 / len; // pixels per block
    if (u > 140) u = 140;
    C2D_DrawRectSolid(px - 0.45f * u, py - 0.2f * u, 0, 0.9f * u, 1.1f * u, black); // body
    C2D_DrawRectSolid(px - 0.35f * u, py + 0.9f * u, 0, 0.2f * u, 0.6f * u, black); // legs
    C2D_DrawRectSolid(px + 0.15f * u, py + 0.9f * u, 0, 0.2f * u, 0.6f * u, black);
    for (int side = -1; side <= 1; side += 2) // long claws
        for (int i = 0; i < 3; i++)
            C2D_DrawLine(px + side * 0.4f * u, py, black, px + side * (1.0f + i * 0.2f) * u, py + (0.3f + i * 0.35f) * u, black, 0.09f * u + 1, 0);
    shadowEye(px - 0.2f * u, py + 0.3f * u, 0.12f * u);
    shadowEye(px + 0.22f * u, py + 0.6f * u, 0.09f * u);
    shadowHead(px, py - 1.3f * u, 1.6f * u);
}
}
