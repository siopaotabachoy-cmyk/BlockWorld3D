#pragma once
// Dreamy sky: golden hour, pink sunset and blue night, with bloom, stars and water sparkles
#include <citro2d.h>
#include <cmath>

static int shaderOn = 1, shaderQuality = 2; // Settings > Shader. quality: 0 low, 1 medium, 2 HD
static int skyLook = 0; // 0 cycle, 1 golden, 2 pink, 3 night, 4 classic (the old sky), 5 bright day
static float cloudTint[4] = {255, 255, 255, 0}; // color and strength
static float cloudSize = 1; // bigger, fluffier clouds on a bright day

struct DreamLook { float high[3], mid[3], low[3], light[3], glow[3], cloud[3], haze; };
static const DreamLook dreamLooks[4] = {
    // golden hour
    {{196,150,104}, {236,188,108}, {255,224,140}, {1.14f,0.93f,0.62f}, {255,226,140}, {255,210,140}, 16},
    // pink sunset
    {{168,134,196}, {232,156,186}, {255,188,140}, {1.04f,0.82f,0.86f}, {255,200,130}, {246,170,200}, 15},
    // blue night
    {{6,10,40},     {14,34,92},    {30,66,128},   {0.34f,0.48f,0.82f}, {120,170,255}, {50,76,140},   13},
    // bright day: deep blue sky, warm sunlight, big white clouds
    {{62,112,190},  {112,164,222},  {194,210,220},  {1.02f,0.98f,0.86f}, {255,238,184}, {255,247,234}, 8},
};

// how strong each look is (all 0 = the normal sky), and where the sun is drawn
static bool sakura = false; // cherry valley world, set before it opens
struct Dream { float w[4]; float all, angle, sunH; };
static float clamp01(float x) { return x < 0 ? 0 : x > 1 ? 1 : x; }
static Dream dreamNow(float angle, float gloom) {
    Dream d = {{0, 0, 0, 0}, 0, angle, sinf(angle)};
    if (skyLook == 4 || !shaderOn) return d;
    int chosen = skyLook ? skyLook : sakura ? 1 : 0; // sakura worlds start in golden hour
    if (chosen) { // a look picked in Settings: hold the sun in place (game time still runs)
        const float held[4] = {3.14159f - 0.36f, 3.14159f - 0.13f, 3.14159f + 0.6f, 3.14159f - 0.9f};
        int look = chosen == 5 ? 3 : chosen - 1;
        d.angle = held[look];
        d.sunH = sinf(d.angle);
        d.w[look] = 1;
    } else {
        d.w[0] = clamp01(1 - fabsf(d.sunH - 0.4f) / 0.34f);
        d.w[1] = clamp01(1 - fabsf(d.sunH) / 0.4f);
        d.w[2] = clamp01((-d.sunH - 0.06f) / 0.3f);
        d.w[3] = clamp01((d.sunH - 0.4f) / 0.3f);
    }
    float sum = d.w[0] + d.w[1] + d.w[2] + d.w[3];
    float fit = (sum > 1 ? 1 / sum : 1) * (1 - clamp01(gloom)); // rain and storms stay grey
    for (int i = 0; i < 4; i++) { d.w[i] *= fit; d.all += d.w[i]; }
    return d;
}
// moves a normal value toward the looks
static float dreamMix(const Dream &d, float normal, float a, float b, float c, float e) {
    return normal + d.w[0] * (a - normal) + d.w[1] * (b - normal) + d.w[2] * (c - normal) + d.w[3] * (e - normal);
}
#define DREAM(d, normal, field) dreamMix(d, normal, dreamLooks[0].field, dreamLooks[1].field, dreamLooks[2].field, dreamLooks[3].field)
static u32 dreamColor(const Dream &d, u32 c, int which) { // which: 0 high, 1 mid, 2 low
    int out[3];
    for (int i = 0; i < 3; i++) {
        float was = (c >> (8 * i)) & 255;
        out[i] = which == 0 ? (int)DREAM(d, was, high[i]) : which == 1 ? (int)DREAM(d, was, mid[i]) : (int)DREAM(d, was, low[i]);
    }
    return C2D_Color32(out[0], out[1], out[2], 255);
}

// the camera, so sky things stay in place when you look around
struct DreamCam { float sy, cy, sps, cps; };
static float skyZoom = 1; // above 1 while you look through the spyglass
static bool dreamProject(const DreamCam &c, float dx, float dy, float dz, float &px, float &py) {
    float ahead = c.sy * c.cps * dx + c.sps * dy + c.cy * c.cps * dz;
    if (ahead < 0.3f) return false;
    px = 200 + (c.cy * dx - c.sy * dz) / ahead * 230 * skyZoom;
    py = 120 - (-c.sps * c.sy * dx + c.cps * dy - c.sps * c.cy * dz) / ahead * 230 * skyZoom;
    return px > -90 && px < 490 && py > -90 && py < 330;
}
// a soft round light: solid in the middle, fading to nothing at the edge
static void glowDisc(float x, float y, float r, const float *rgb, int alpha) {
    if (alpha <= 0) return;
    u32 mid = C2D_Color32((u8)rgb[0], (u8)rgb[1], (u8)rgb[2], (u8)alpha);
    u32 edge = C2D_Color32((u8)rgb[0], (u8)rgb[1], (u8)rgb[2], 0);
    for (int i = 0; i < 20; i++) {
        float a = i * 0.314159f, b = (i + 1) * 0.314159f;
        C2D_DrawTriangle(x, y, mid, x + cosf(a) * r, y + sinf(a) * r, edge, x + cosf(b) * r, y + sinf(b) * r, edge, 0);
    }
}
static void dreamStars(const Dream &d, const DreamCam &cam, float sec) {
    float night = d.w[2];
    if (night <= 0.05f) return;
    const float blue[3] = {150, 190, 255};
    for (int i = 0; i < 150; i++) {
        float round = i * 2.39996f, high = 0.06f + (i * 37 % 150) / 150.0f * 1.35f, px, py;
        if (!dreamProject(cam, cosf(high) * sinf(round), sinf(high), cosf(high) * cosf(round), px, py)) continue;
        float twinkle = 0.6f + 0.4f * sinf(sec * (1.5f + i % 5 * 0.4f) + i);
        u8 a = (u8)(night * twinkle * 255);
        float size = i % 11 == 0 ? 2 : 1;
        C2D_DrawRectSolid(px, py, 0, size, size, C2D_Color32(225, 236, 255, a));
        if (i % 23 == 0) { // a few bright ones with a cross shine
            glowDisc(px + 1, py + 1, 7, blue, (int)(night * twinkle * 90));
            C2D_DrawRectSolid(px - 2, py + 0.5f, 0, 6, 1, C2D_Color32(210, 228, 255, a / 2));
            C2D_DrawRectSolid(px + 0.5f, py - 2, 0, 1, 6, C2D_Color32(210, 228, 255, a / 2));
        }
    }
}
// sun or moon with its halo, painted behind the blocks
static void dreamSunMoon(const Dream &d, const DreamCam &cam) {
    for (int i = 0; i < 2; i++) {
        float sign = i ? -1 : 1, px, py;
        float dy = d.sunH * sign;
        if (dy < -0.12f || !dreamProject(cam, cosf(d.angle) * sign, dy, 0, px, py)) continue;
        const float moon[3] = {130, 175, 255};
        float warm[3];
        for (int k = 0; k < 3; k++) { const float base[3] = {255, 236, 170}; warm[k] = DREAM(d, base[k], glow[k]); }
        const float *tone = i ? moon : warm;
        glowDisc(px, py, i ? 48 : 120, tone, (int)((i ? 80 : 110) * d.all));
        glowDisc(px, py, i ? 26 : 46, tone, (int)((i ? 110 : 190) * d.all));
        if (i && d.w[2] > 0.5f) { // crescent moon
            u32 c = C2D_Color32(236, 244, 255, 255);
            for (int k = 0; k < 16; k++) {
                float a = -1.5708f + k * 0.19635f, b = a + 0.19635f, r = 14;
                float ox0 = px + cosf(a) * r, oy0 = py + sinf(a) * r, ox1 = px + cosf(b) * r, oy1 = py + sinf(b) * r;
                float ix0 = px + cosf(a) * r * 0.35f, ix1 = px + cosf(b) * r * 0.35f;
                C2D_DrawTriangle(ox0, oy0, c, ox1, oy1, c, ix1, oy1, c, 0);
                C2D_DrawTriangle(ox0, oy0, c, ix1, oy1, c, ix0, oy0, c, 0);
            }
        } else if (!i && d.w[0] > 0.6f) { // golden hour: a glowing square sun
            u32 c = C2D_Color32(255, 250, 214, 255);
            C2D_DrawTriangle(px, py - 18, c, px + 18, py, c, px, py + 18, c, 0);
            C2D_DrawTriangle(px, py - 18, c, px, py + 18, c, px - 18, py, c, 0);
        } else {
            C2D_DrawCircleSolid(px, py, 0, i ? 9 : 13, i ? C2D_Color32(225, 232, 250, 255) : C2D_Color32(255, 248, 206, 255));
        }
    }
}
// light spilling over the blocks. clear(dx, dy) says if nothing stands between you and it
template <class Clear> static void dreamBloom(const Dream &d, const DreamCam &cam, Clear clear) {
    if (d.all <= 0.05f) return;
    float sign = d.sunH < -0.06f ? -1 : 1, dx = cosf(d.angle) * sign, dy = d.sunH * sign, px, py;
    if (!dreamProject(cam, dx, dy, 0, px, py) || !clear(dx, dy)) return;
    float tone[3];
    for (int k = 0; k < 3; k++) tone[k] = DREAM(d, 255, glow[k]);
    float power = sign < 0 ? 0.5f : 1;
    glowDisc(px, py, 150, tone, (int)(46 * d.all * power));
    glowDisc(px, py, 55, tone, (int)(80 * d.all * power));
    if (sakura && sign > 0) { // soft sun rays
        u32 bright = C2D_Color32((u8)tone[0], (u8)tone[1], (u8)tone[2], (u8)(38 * d.all)), gone = bright & 0xFFFFFF;
        for (int i = 0; i < 6; i++) {
            float a = 0.35f + i * 0.48f, w = i % 2 ? 0.05f : 0.09f;
            C2D_DrawTriangle(px, py, bright, px + cosf(a - w) * 300, py + sinf(a - w) * 300, gone,
                             px + cosf(a + w) * 300, py + sinf(a + w) * 300, gone, 0);
        }
    }
    if (sign > 0) { // little lens flares toward the middle of the screen
        const float spot[3][2] = {{0.55f, 9}, {1.25f, 16}, {1.6f, 6}};
        for (auto &s : spot) glowDisc(px + (200 - px) * s[0], py + (120 - py) * s[0], s[1], tone, (int)(48 * d.all));
    }
}
// a gentle color wash over the whole view
static void dreamWash(const Dream &d) {
    const float tone[4][4] = {{255, 190, 80, 26}, {255, 130, 190, 24}, {40, 80, 200, 22}, {255, 196, 90, 5}};
    for (int i = 0; i < 4; i++)
        if (d.w[i] > 0.02f)
            C2D_DrawRectSolid(0, 0, 0, 400, 240, C2D_Color32((u8)tone[i][0], (u8)tone[i][1], (u8)tone[i][2], (u8)(tone[i][3] * d.w[i])));
}
// glints on the water. water(x, z, y) finds the surface, seen(x, y, z) says if you can see it
template <class Water, class Seen>
static void dreamSparkles(const Dream &d, const DreamCam &cam, const float *eye, float sec, Water water, Seen seen) {
    if (d.all <= 0.05f) return;
    float toward = cosf(d.angle) * (d.sunH < -0.06f ? -1 : 1) >= 0 ? 1.0f : -1.0f;
    float tone[3];
    for (int k = 0; k < 3; k++) tone[k] = DREAM(d, 255, glow[k]);
    for (int i = 0; i < 100; i++) { // sun glitter
        float blink = sinf(sec * (2.5f + i % 4) + i * 1.7f);
        if (blink <= 0) continue;
        // a path of light on the water, toward the sun or moon
        float x = floorf(eye[0]) + toward * (2 + i * 0.2f) + (i * 7 % 10) * 0.1f;
        float z = floorf(eye[2]) + ((i * 53 % 17) - 8) * (0.25f + i * 0.006f), y, px, py;
        if (!water(x, z, y)) continue;
        float vx = x - eye[0], vy = y - eye[1], vz = z - eye[2], len = sqrtf(vx * vx + vy * vy + vz * vz);
        if (len < 1 || !dreamProject(cam, vx / len, vy / len, vz / len, px, py) || !seen(x, y, z)) continue;
        u8 a = (u8)(blink * d.all * 230);
        u32 c = C2D_Color32((u8)tone[0], (u8)tone[1], (u8)tone[2], a);
        C2D_DrawRectSolid(px - 3, py, 0, 7, 1, c);
        C2D_DrawRectSolid(px - 1, py - 1, 0, 3, 3, C2D_Color32(255, 255, 255, a));
    }
}
