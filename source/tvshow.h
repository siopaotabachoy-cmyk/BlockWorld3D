#pragma once
// The TV plays your GIFs. Aim the crosshair at a TV and press ZR for the next one.
// Included by world.h, after get() and facing()
#include "tvart.h"

namespace bw {
static int tvNow = 0; // which GIF every TV is showing
const int TVMAX = 8;  // TVs near you that light up at once

static void tvNext() { tvNow = (tvNow + 1) % TVCHANNELS; }

// draws the picture on every switched-on TV near you. call with the world's 3D settings on
static void drawTvs(C3D_BufInfo *buffers, const Vtx *world, C3D_Tex *worldTex, const float *eye) {
    static C3D_Tex tex;
    static Vtx *vbo = nullptr;
    static int ready = 0, shown = -1;
    if (!ready) {
        vbo = (Vtx *)linearAlloc(TVMAX * 6 * sizeof(Vtx));
        ready = vbo && C3D_TexInit(&tex, 256, 128, GPU_RGB565) ? 1 : -1;
        if (ready > 0) C3D_TexSetFilter(&tex, GPU_LINEAR, GPU_LINEAR);
    }
    if (ready < 0) return;

    int count = 0;
    const int ex = (int)floorf(eye[0]), ey = (int)floorf(eye[1]), ez = (int)floorf(eye[2]);
    for (int x = ex - 12; x <= ex + 12; x++)
        for (int y = ey - 6; y <= ey + 6; y++)
            for (int z = ez - 12; z <= ez + 12; z++) {
                if (count >= TVMAX * 6 || get(x, y, z) != TV || off[x][y][z]) continue;
                const int dir = facing(x, y, z);
                // one corner of the screen. side 0 = the left of the picture as you look at it
                auto corner = [&](int side, int low) {
                    const float lx = (side == 0) != (dir == 1) ? 0.93f : 0.07f, lz = 0.543f;
                    const float px = dir == 0 ? lx : dir == 1 ? lz : dir == 2 ? 1 - lx : 1 - lz;
                    const float pz = dir == 0 ? lz : dir == 1 ? lx : dir == 2 ? 1 - lz : lx;
                    const float u = side ? TVW / 256.0f : 0, v = low ? 1 - TVH / 128.0f : 1;
                    return Vtx{x + px, y + (low ? 0.23f : 0.75f), z + pz, u, v, 255, 255, 255, 255}; // 255 = glows
                };
                const Vtx a = corner(0, 0), b = corner(1, 0), c = corner(1, 1), d = corner(0, 1);
                const Vtx q[6] = {a, b, c, a, c, d};
                memcpy(vbo + count, q, sizeof(q));
                count += 6;
            }
    if (!count) return;

    const int frame = tvChannel[tvNow].first + (int)(osGetTime() / tvChannel[tvNow].ms % tvChannel[tvNow].frames);
    if (frame != shown) { // copy the new frame in. the 3DS keeps pictures in little 8 x 8 tiles
        shown = frame;
        u16 *out = (u16 *)tex.data;
        for (int r = 0; r < TVH; r++)
            for (int c = 0; c < TVW; c++) {
                int m = 0;
                for (int k = 0; k < 3; k++) m |= ((c >> k) & 1) << (2 * k) | ((r >> k) & 1) << (2 * k + 1);
                out[((r / 8) * (256 / 8) + c / 8) * 64 + m] = tvPix[frame][r * TVW + c];
            }
        C3D_TexFlush(&tex);
    }
    GSPGPU_FlushDataCache(vbo, count * sizeof(Vtx));
    C3D_TexBind(0, &tex);
    BufInfo_Init(buffers);
    BufInfo_Add(buffers, vbo, sizeof(Vtx), 3, 0x210);
    C3D_SetBufInfo(buffers);
    C3D_DrawArrays(GPU_TRIANGLES, 0, count);
    BufInfo_Init(buffers); // back to the world
    BufInfo_Add(buffers, world, sizeof(Vtx), 3, 0x210);
    C3D_SetBufInfo(buffers);
    C3D_TexBind(0, worldTex);
}
}
