#pragma once
// Mobs from add-ons: they walk around and are friendly. Include after mobs.h
#include "mobpack.h"

namespace bw {
struct Pet { int count; Vtx *shape, *draw; C3D_Tex tex; float x, y, z, vy, yaw, wait; };
static Pet pets[PET_TYPES];

static void loadPets(const float *spawn) {
    memset(pets, 0, sizeof(pets));
    for (int i = 0; i < PET_TYPES && worldMods; i++) {
        Pet &p = pets[i];
        char path[64], magic[4];
        snprintf(path, sizeof(path), "sdmc:/3ds/BlockWorld3D/mods/mob%d.bin", i);
        FILE *f = fopen(path, "rb");
        if (!f) continue;
        unsigned n = 0;
        static unsigned char skin[64 * 64 * 4];
        if (fread(magic, 4, 1, f) == 1 && !memcmp(magic, "BWM1", 4) && fread(&n, 4, 1, f) == 1 && n && n <= (unsigned)PET_VERTS) {
            p.shape = (Vtx *)malloc(n * sizeof(Vtx));
            p.draw = (Vtx *)linearAlloc(n * sizeof(Vtx));
            bool ok = p.shape && p.draw;
            for (unsigned k = 0; ok && k < n; k++) {
                PetVtx v;
                ok = fread(&v, sizeof(v), 1, f) == 1;
                p.shape[k] = {v.x, v.y, v.z, v.u, v.v, 230, 230, 230, 0};
            }
            if (ok && fread(skin, sizeof(skin), 1, f) == 1 && C3D_TexInit(&p.tex, 64, 64, GPU_RGBA8)) {
                C3D_TexSetFilter(&p.tex, GPU_NEAREST, GPU_NEAREST);
                u32 *out = (u32 *)p.tex.data;
                for (int y = 0; y < 64; y++)
                    for (int x = 0; x < 64; x++) {
                        const unsigned char *c = skin + (y * 64 + x) * 4;
                        int m = 0;
                        for (int b = 0; b < 3; b++) m |= ((x >> b) & 1) << (2 * b) | ((y >> b) & 1) << (2 * b + 1);
                        out[((y / 8) * 8 + x / 8) * 64 + m] = (u32)c[0] << 24 | c[1] << 16 | c[2] << 8 | c[3];
                    }
                C3D_TexFlush(&p.tex);
                p.count = n;
                p.x = spawn[0] + i - 1.5f; p.y = spawn[1] + 1; p.z = spawn[2] + 3;
                if (blocked(p.x, p.y, p.z)) { p.x = spawn[0]; p.y = spawn[1]; p.z = spawn[2]; }
            }
        }
        fclose(f);
        if (!p.count) { free(p.shape); linearFree(p.draw); p.shape = p.draw = nullptr; }
    }
}
static void updatePets(float dt) {
    for (Pet &p : pets) {
        if (!p.count) continue;
        if ((p.wait -= dt) <= 0) { p.wait = 2 + rand() % 4; p.yaw = (rand() % 628) / 100.0f; }
        float speed = p.wait > 1.5f ? 0.8f : 0; // walk, then rest a moment
        float nx = p.x + sinf(p.yaw) * speed * dt, nz = p.z + cosf(p.yaw) * speed * dt;
        bool ground = blocked(p.x, p.y - 0.1f, p.z), bumped = false;
        if (!blocked(nx, p.y, p.z)) p.x = nx; else bumped = true;
        if (!blocked(p.x, p.y, nz)) p.z = nz; else bumped = true;
        if (bumped && ground && speed > 0) p.vy = 7;
        p.vy -= 20 * dt;
        float ny = p.y + p.vy * dt;
        if (ny < H - 2 && !blocked(p.x, ny, p.z)) p.y = ny;
        else p.vy = 0;
    }
}
// draws each mob with its own skin, then puts the world's buffer and texture back
static void drawPets(C3D_BufInfo *buffers, Vtx *world, C3D_Tex *worldTex) {
    for (Pet &p : pets) {
        if (!p.count) continue;
        float s = sinf(p.yaw), c = cosf(p.yaw);
        for (int i = 0; i < p.count; i++) {
            Vtx v = p.shape[i];
            float x = v.x, z = v.z;
            v.x = p.x + x * c + z * s; v.y += p.y; v.z = p.z - x * s + z * c;
            p.draw[i] = v;
        }
        GSPGPU_FlushDataCache(p.draw, p.count * sizeof(Vtx));
        BufInfo_Init(buffers);
        BufInfo_Add(buffers, p.draw, sizeof(Vtx), 3, 0x210);
        C3D_TexBind(0, &p.tex);
        C3D_DrawArrays(GPU_TRIANGLES, 0, p.count);
    }
    BufInfo_Init(buffers);
    BufInfo_Add(buffers, world, sizeof(Vtx), 3, 0x210);
    C3D_TexBind(0, worldTex);
}
static void freePets() {
    for (Pet &p : pets) {
        if (!p.count) continue;
        free(p.shape);
        linearFree(p.draw);
        C3D_TexDelete(&p.tex);
        p.count = 0;
    }
}
}
