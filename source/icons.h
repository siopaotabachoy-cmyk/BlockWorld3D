#pragma once
// Inventory icons: a small 3D picture of the real block, furniture or mob, drawn once and then reused.
// Include after pets.h and before invmenu.h
namespace bw {
const int ICON = 24, ICON_COLS = 21, ICON_SLOTS = ICON_COLS * 20; // room for every block number a byte can hold
const int SHAPEICON = ICON_SLOTS - 4; // sapling, ladder, wood stairs, stone stairs
static C3D_Tex iconSheet;
static const C3D_Tex *iconBlocks = nullptr; // the world's block textures
static bool iconSheetOn = false, iconDone[ICON_SLOTS];

// call after makeTexture, so icons follow the block pictures
static void startIcons(const C3D_Tex *blocks) {
    if (!iconSheetOn) iconSheetOn = C3D_TexInit(&iconSheet, 512, 512, GPU_RGBA8);
    if (!iconSheetOn) return;
    C3D_TexSetFilter(&iconSheet, GPU_NEAREST, GPU_NEAREST);
    memset(iconSheet.data, 0, 512 * 512 * 4);
    memset(iconDone, 0, sizeof(iconDone));
    iconBlocks = blocks;
}
static int texelAt(int x, int y, int width) { // the GPU stores pixels in 8x8 Z-order blocks
    int m = 0;
    for (int b = 0; b < 3; b++) m |= ((x >> b) & 1) << (2 * b) | ((y >> b) & 1) << (2 * b + 1);
    return ((y / 8) * (width / 8) + x / 8) * 64 + m;
}
// draws triangles seen from the front right and a bit above, with a depth buffer
template <class V> static void renderIcon(int slot, const V *v, int count, const C3D_Tex *tex, bool ownLight) {
    const float sa = 0.5736f, ca = 0.8192f, sp = 0.5f, cp = 0.866f;
    auto view = [&](const V &q, float *o) {
        o[0] = q.x * ca - q.z * sa;
        o[1] = -q.x * sa * sp + q.y * cp - q.z * ca * sp;
        o[2] = q.x * sa * cp + q.y * sp + q.z * ca * cp; // bigger is nearer
    };
    float lo[2] = {1e9f, 1e9f}, hi[2] = {-1e9f, -1e9f};
    for (int i = 0; i < count; i++) {
        float o[3];
        view(v[i], o);
        for (int k = 0; k < 2; k++) { if (o[k] < lo[k]) lo[k] = o[k]; if (o[k] > hi[k]) hi[k] = o[k]; }
    }
    float wide = hi[0] - lo[0] > hi[1] - lo[1] ? hi[0] - lo[0] : hi[1] - lo[1];
    if (wide <= 0) return;
    float scale = (ICON - 1) / wide;
    float depth[ICON * ICON];
    for (float &d : depth) d = -1e9f;
    u32 *out = (u32 *)iconSheet.data;
    const u32 *in = (const u32 *)tex->data;
    int ox = slot % ICON_COLS * ICON, oy = slot / ICON_COLS * ICON;
    for (int i = 0; i + 2 < count; i += 3) {
        float p[3][3];
        for (int k = 0; k < 3; k++) {
            view(v[i + k], p[k]);
            p[k][0] = ICON / 2 + (p[k][0] - (lo[0] + hi[0]) / 2) * scale;
            p[k][1] = ICON / 2 - (p[k][1] - (lo[1] + hi[1]) / 2) * scale;
        }
        float area = (p[1][0] - p[0][0]) * (p[2][1] - p[0][1]) - (p[2][0] - p[0][0]) * (p[1][1] - p[0][1]);
        if (fabsf(area) < 0.001f) continue;
        int light = 255;
        if (!ownLight) { // mobs: light the top most
            float ax = v[i + 1].x - v[i].x, ay = v[i + 1].y - v[i].y, az = v[i + 1].z - v[i].z;
            float bx = v[i + 2].x - v[i].x, by = v[i + 2].y - v[i].y, bz = v[i + 2].z - v[i].z;
            float nx = ay * bz - az * by, ny = az * bx - ax * bz, nz = ax * by - ay * bx;
            float len = sqrtf(nx * nx + ny * ny + nz * nz);
            if (len > 0) light = (int)(255 * (0.72f + 0.28f * fabsf(ny) / len - 0.12f * fabsf(nx) / len));
        }
        for (int y = 0; y < ICON; y++)
            for (int x = 0; x < ICON; x++) {
                float px = x + 0.5f, py = y + 0.5f;
                float a = ((p[1][0] - px) * (p[2][1] - py) - (p[2][0] - px) * (p[1][1] - py)) / area;
                float b = ((p[2][0] - px) * (p[0][1] - py) - (p[0][0] - px) * (p[2][1] - py)) / area;
                float c = 1 - a - b;
                if (a < -0.001f || b < -0.001f || c < -0.001f) continue;
                float near = a * p[0][2] + b * p[1][2] + c * p[2][2];
                if (near <= depth[y * ICON + x]) continue;
                int tx = (int)((a * v[i].u + b * v[i + 1].u + c * v[i + 2].u) * tex->width);
                int ty = (int)((1 - (a * v[i].v + b * v[i + 1].v + c * v[i + 2].v)) * tex->height);
                if (tx < 0 || ty < 0 || tx >= tex->width || ty >= tex->height) continue;
                u32 texel = in[texelAt(tx, ty, tex->width)];
                if ((texel & 255) < 128) continue; // see-through
                int r = (texel >> 24) * light / 255, g = (texel >> 16 & 255) * light / 255, bl = (texel >> 8 & 255) * light / 255;
                if (ownLight) { r = r * v[i].r / 255; g = g * v[i].g / 255; bl = bl * v[i].b / 255; }
                depth[y * ICON + x] = near;
                out[texelAt(ox + x, oy + y, 512)] = (u32)r << 24 | g << 16 | bl << 8 | 255;
            }
    }
}
// slots: blocks first, then the critters, then add-on mobs
static void buildIcon(int slot) {
    static Vtx v[HELDV];
    if (slot >= SHAPEICON) { // stairs are turned so you see the step
        const int kind = SAPLING + slot - SHAPEICON;
        int n = 0;
        shapeMesh(v, n, HELDV, kind, SAPSTAGES - 1, 0, -0.5f, 0, 0, kind >= STAIRS ? -1.0f : 1.0f, 255);
        renderIcon(slot, v, n, iconBlocks, true);
    } else if (slot < TYPES) {
        int n = heldMesh(v, slot);
        renderIcon(slot, v, n, iconBlocks, true);
    } else if (slot < TYPES + CRITTERS) {
        const float u = (23 % 4 * 16 + 8) / 64.0f, tv = 1 - (23 / 4 * 16 + 8) / 512.0f; // the white tile
        int n = 0;
        for (const Part &part : critterParts[slot - TYPES]) {
            if (part.b[3] <= part.b[0]) continue;
            const u8 *col = critterPal[part.c];
            for (int f = 0; f < 6 && n + 6 <= HELDV; f++) {
                int axis = f / 2, a1 = (axis + 1) % 3, a2 = (axis + 2) % 3;
                int light = axis == 1 ? (f & 1 ? 255 : 150) : axis == 0 ? 195 : 230;
                const int q[6][2] = {{0, 0}, {1, 0}, {1, 1}, {0, 0}, {1, 1}, {0, 1}};
                for (int k = 0; k < 6; k++) {
                    float pt[3];
                    pt[axis] = part.b[axis + (f & 1) * 3];
                    pt[a1] = part.b[a1 + q[k][0] * 3];
                    pt[a2] = part.b[a2 + q[k][1] * 3];
                    v[n++] = {pt[0], pt[1], pt[2], u, tv, (u8)(col[0] * light / 255), (u8)(col[1] * light / 255), (u8)(col[2] * light / 255), 0};
                }
            }
        }
        renderIcon(slot, v, n, iconBlocks, true);
    } else {
        Pet &p = pets[slot - TYPES - CRITTERS];
        if (p.count && p.shape) renderIcon(slot, p.shape, p.count, &p.tex, false);
    }
}
static void drawIcon(int slot, float x, float y, float size = 1) {
    if (!iconSheetOn || !iconBlocks || slot < 0 || slot >= ICON_SLOTS) return;
    if (!iconDone[slot]) { // only the first time it is on screen
        buildIcon(slot);
        iconDone[slot] = true;
        C3D_TexFlush(&iconSheet);
    }
    static Tex3DS_SubTexture part[ICON_SLOTS];
    float left = slot % ICON_COLS * ICON, top = slot / ICON_COLS * ICON;
    part[slot] = {ICON, ICON, left / 512, 1 - top / 512, (left + ICON) / 512, 1 - (top + ICON) / 512};
    C2D_Image image = {&iconSheet, &part[slot]};
    C2D_DrawImageAt(image, x, y, 0, nullptr, size, size);
}
}
