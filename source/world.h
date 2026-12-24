#pragma once
#include <3ds.h>
#include <citro2d.h>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

extern "C" const u8 vshader_shbin[];
extern "C" const u32 vshader_shbin_size;

namespace bw {
const int W = 48, H = 24, D = 48;
static unsigned char map[W][H][D];
enum { AIR, GRASS, DIRT, STONE, WOOD, LEAF, TYPES };

static int get(int x, int y, int z) {
    if (y >= H) return AIR;
    if (x < 0 || z < 0 || y < 0 || x >= W || z >= D) return STONE;
    return map[x][y][z];
}
static float rnd(int x, int z, unsigned seed) {
    unsigned n = x * 374761393u + z * 668265263u + seed * 1442695041u;
    n = (n ^ (n >> 13)) * 1274126177u;
    return ((n >> 8) & 1023) / 1023.0f;
}
static void generate(unsigned seed) {
    memset(map, 0, sizeof(map));
    for (int x = 0; x < W; x++)
        for (int z = 0; z < D; z++) {
            int gx = x / 8, gz = z / 8;
            float fx = (x % 8) / 8.0f, fz = (z % 8) / 8.0f;
            float a = rnd(gx, gz, seed) * (1 - fx) + rnd(gx + 1, gz, seed) * fx;
            float b = rnd(gx, gz + 1, seed) * (1 - fx) + rnd(gx + 1, gz + 1, seed) * fx;
            int h = 4 + (int)((a * (1 - fz) + b * fz) * 8);
            for (int y = 0; y <= h; y++) map[x][y][z] = y == h ? GRASS : y > h - 3 ? DIRT : STONE;
        }
    for (int x = 3; x < W - 3; x += 7)
        for (int z = 3; z < D - 3; z += 7) {
            if (rnd(x, z, seed + 7) < 0.5f) continue;
            if (abs(x - W / 2) < 5 && abs(z - D / 2) < 5) continue; // keep spawn clear
            int y = H - 1;
            while (y > 0 && !map[x][y][z]) y--;
            for (int dx = -2; dx <= 2; dx++)
                for (int dz = -2; dz <= 2; dz++)
                    for (int dy = 3; dy <= 5; dy++)
                        if (dy < 5 || (dx * dx <= 1 && dz * dz <= 1)) map[x + dx][y + dy][z + dz] = LEAF;
            for (int i = 1; i <= 4; i++) map[x][y + i][z] = WOOD;
        }
}

struct Hit { int block, side; float dist; int cell[3], prev[3]; };

static Hit trace(const float *o, const float *d, float maxDist) {
    Hit r = {AIR, 0, maxDist, {0, 0, 0}, {0, 0, 0}};
    int c[3], step[3];
    float next[3], delta[3];
    for (int i = 0; i < 3; i++) {
        c[i] = (int)floorf(o[i]);
        step[i] = d[i] < 0 ? -1 : 1;
        delta[i] = d[i] == 0 ? 1e9f : fabsf(1.0f / d[i]);
        next[i] = (d[i] < 0 ? o[i] - c[i] : c[i] + 1 - o[i]) * delta[i];
    }
    while (true) {
        int i = next[0] < next[1] ? (next[0] < next[2] ? 0 : 2) : (next[1] < next[2] ? 1 : 2);
        if (next[i] > maxDist) return r;
        memcpy(r.prev, c, sizeof(c));
        c[i] += step[i];
        if (c[0] < 0 || c[2] < 0 || c[1] < 0 || c[0] >= W || c[2] >= D) return r;
        if (get(c[0], c[1], c[2])) {
            r.block = map[c[0]][c[1]][c[2]];
            r.side = i;
            r.dist = next[i];
            memcpy(r.cell, c, sizeof(c));
            return r;
        }
        next[i] += delta[i];
    }
}

static bool blocked(float x, float y, float z) {
    for (float dx = -0.25f; dx < 0.3f; dx += 0.5f)
        for (float dz = -0.25f; dz < 0.3f; dz += 0.5f)
            for (float dy = 0; dy < 1.8f; dy += 0.85f)
                if (get((int)floorf(x + dx), (int)floorf(y + dy), (int)floorf(z + dz))) return true;
    return false;
}

struct Vtx { float x, y, z; u8 r, g, b, a; };
const int MAXV = 20000 * 6;

// Only faces that touch air. Each block gets a slightly different shade.
static int mesh(Vtx *v, const int rgb[][3]) {
    int n = 0;
    for (int x = 0; x < W; x++)
    for (int y = 0; y < H; y++)
    for (int z = 0; z < D; z++) {
        int t = map[x][y][z];
        if (!t) continue;
        for (int f = 0; f < 6; f++) {
            int axis = f / 2, dir = f & 1, c[3] = {x, y, z};
            c[axis] += dir ? 1 : -1;
            if (get(c[0], c[1], c[2])) continue;
            int shade = axis == 1 ? (dir ? 100 : 55) : axis == 0 ? 80 : 68;
            int a1 = (axis + 1) % 3, a2 = (axis + 2) % 3;
            // grass sides are split: dirt below, green on top
            int nu = t == GRASS && axis == 0 ? 2 : 1, nv = t == GRASS && axis == 2 ? 2 : 1;
            if (n + nu * nv * 6 > MAXV) return n;
            for (int i = 0; i < nu; i++)
            for (int j = 0; j < nv; j++) {
                int noise = 88 + (int)(rnd(x * 2 + i + y * 31, z * 2 + j + f * 57, 99) * 24);
                const int *col = rgb[t];
                if (t == GRASS && axis != 1 && !(axis == 0 ? i : j)) col = rgb[DIRT]; // dirt sides
                u8 cc[3];
                for (int k = 0; k < 3; k++) {
                    int val = col[k] * shade * noise / 10000;
                    cc[k] = val > 255 ? 255 : val;
                }
                const int uv[6][2] = {{0, 0}, {1, 0}, {1, 1}, {0, 0}, {1, 1}, {0, 1}};
                for (int q = 0; q < 6; q++) {
                    float p[3] = {(float)x, (float)y, (float)z};
                    p[axis] += dir;
                    p[a1] += (i + uv[q][0]) / (float)nu;
                    p[a2] += (j + uv[q][1]) / (float)nv;
                    v[n++] = {p[0], p[1], p[2], cc[0], cc[1], cc[2], 255};
                }
            }
        }
    }
    return n;
}
}

static void runWorld(unsigned seed, int mode, C3D_RenderTarget *top, C3D_RenderTarget *bottom) {
    using namespace bw;
    const char *names[TYPES] = {"", "Grass", "Dirt", "Stone", "Wood", "Leaves"};
    const int rgb[TYPES][3] = {{0, 0, 0}, {90, 170, 60}, {135, 95, 60}, {130, 130, 135}, {110, 80, 45}, {50, 125, 50}};
    bool creative = mode == 1;
    int have[TYPES] = {0}, pick = GRASS;
    generate(seed);
    float p[3] = {W / 2 + 0.5f, H - 1, D / 2 + 0.5f}, yaw = 0, pitch = -0.2f, vy = 0;
    while (p[1] > 1 && !blocked(p[0], p[1] - 0.1f, p[2])) p[1] -= 0.1f;
    C2D_TextBuf tb = C2D_TextBufNew(256);
    osSetSpeedupEnable(true);
    u64 last = osGetTime();

    Vtx *vbo = (Vtx *)linearAlloc(MAXV * sizeof(Vtx));
    if (!vbo) { C2D_TextBufDelete(tb); return; }
    DVLB_s *dvlb = DVLB_ParseFile((u32 *)vshader_shbin, vshader_shbin_size);
    shaderProgram_s program;
    shaderProgramInit(&program);
    shaderProgramSetVsh(&program, &dvlb->DVLE[0]);
    int loc = shaderInstanceGetUniformLocation(program.vertexShader, "projection");
    int verts = 0;
    bool dirty = true;

    while (aptMainLoop()) {
        hidScanInput();
        u32 down = hidKeysDown(), held = hidKeysHeld();
        if (down & KEY_START) break;
        u64 now = osGetTime();
        float dt = (now - last) / 1000.0f;
        if (dt > 0.1f) dt = 0.1f;
        last = now;

        // look
        if (held & KEY_Y) yaw -= 2 * dt;
        if (held & KEY_A) yaw += 2 * dt;
        if (held & KEY_X) pitch += 1.5f * dt;
        if (held & KEY_B) pitch -= 1.5f * dt;
        if (pitch > 1.4f) pitch = 1.4f;
        if (pitch < -1.4f) pitch = -1.4f;

        // move
        circlePosition cp;
        hidCircleRead(&cp);
        float side = abs(cp.dx) > 30 ? cp.dx / 156.0f : 0, fwd = abs(cp.dy) > 30 ? cp.dy / 156.0f : 0;
        float sy = sinf(yaw), cy = cosf(yaw);
        float nx = p[0] + (sy * fwd + cy * side) * 4 * dt;
        float nz = p[2] + (cy * fwd - sy * side) * 4 * dt;
        if (!blocked(nx, p[1], p[2])) p[0] = nx;
        if (!blocked(p[0], p[1], nz)) p[2] = nz;
        if (creative) vy = (held & KEY_DUP) ? 5 : (held & KEY_DDOWN) ? -5 : 0;
        else {
            if ((down & KEY_DUP) && blocked(p[0], p[1] - 0.1f, p[2])) vy = 7;
            vy -= 20 * dt;
        }
        float ny = p[1] + vy * dt;
        if (ny < H && !blocked(p[0], ny, p[2])) p[1] = ny;
        else vy = 0;

        // break / place
        float eye[3] = {p[0], p[1] + 1.6f, p[2]};
        float cps = cosf(pitch), sps = sinf(pitch);
        float aim[3] = {sy * cps, sps, cy * cps};
        Hit h = trace(eye, aim, 5);
        if (down & KEY_DLEFT) pick = pick == GRASS ? TYPES - 1 : pick - 1;
        if (down & KEY_DRIGHT) pick = pick == TYPES - 1 ? GRASS : pick + 1;
        if (h.block && (down & KEY_L) && h.cell[1] > 0) {
            have[h.block]++;
            map[h.cell[0]][h.cell[1]][h.cell[2]] = AIR;
            dirty = true;
        } else if (h.block && (down & KEY_R) && h.prev[1] < H && (creative || have[pick])) {
            unsigned char &b = map[h.prev[0]][h.prev[1]][h.prev[2]];
            b = pick;
            dirty = true;
            if (blocked(p[0], p[1], p[2])) b = AIR; // not inside yourself
            else if (!creative) have[pick]--;
        }

        C3D_FrameBegin(C3D_FRAME_SYNCDRAW);
        C2D_TargetClear(top, C2D_Color32(135, 190, 240, 255));
        C2D_SceneBegin(top);
        if (dirty) { // rebuild here: the GPU is done with the last frame
            verts = mesh(vbo, rgb);
            GSPGPU_FlushDataCache(vbo, verts * sizeof(Vtx));
            dirty = false;
        }
        C2D_Flush();
        C3D_FrameDrawOn(top);
        C3D_BindProgram(&program);
        C3D_AttrInfo *attr = C3D_GetAttrInfo();
        AttrInfo_Init(attr);
        AttrInfo_AddLoader(attr, 0, GPU_FLOAT, 3);
        AttrInfo_AddLoader(attr, 1, GPU_UNSIGNED_BYTE, 4);
        C3D_BufInfo *buffers = C3D_GetBufInfo();
        BufInfo_Init(buffers);
        BufInfo_Add(buffers, vbo, sizeof(Vtx), 2, 0x10);
        C3D_TexEnv *env = C3D_GetTexEnv(0);
        C3D_TexEnvInit(env);
        C3D_TexEnvSrc(env, C3D_Both, GPU_PRIMARY_COLOR);
        C3D_TexEnvFunc(env, C3D_Both, GPU_REPLACE);
        for (int i = 1; i < 6; i++) C3D_TexEnvInit(C3D_GetTexEnv(i));
        C3D_CullFace(GPU_CULL_NONE);
        C3D_DepthTest(true, GPU_GREATER, GPU_WRITE_ALL);

        C3D_Mtx proj, view, mvp;
        Mtx_PerspTilt(&proj, C3D_AngleFromDegrees(55), C3D_AspectRatioTop, 0.1f, 80.0f, false);
        float axes[3][3] = {{cy, 0, -sy}, {-sps * sy, cps, -sps * cy}, {-sy * cps, -sps, -cy * cps}};
        Mtx_Identity(&view);
        for (int i = 0; i < 3; i++)
            view.r[i] = FVec4_New(axes[i][0], axes[i][1], axes[i][2],
                                  -(axes[i][0] * eye[0] + axes[i][1] * eye[1] + axes[i][2] * eye[2]));
        Mtx_Multiply(&mvp, &proj, &view);
        C3D_FVUnifMtx4x4(GPU_VERTEX_SHADER, loc, &mvp);
        if (verts) C3D_DrawArrays(GPU_TRIANGLES, 0, verts);

        C2D_Prepare(); // back to 2D
        C2D_SceneBegin(top);
        C3D_DepthTest(false, GPU_ALWAYS, GPU_WRITE_ALL);
        C2D_DrawRectSolid(196, 119, 0, 8, 2, C2D_Color32(255, 255, 255, 255));
        C2D_DrawRectSolid(199, 116, 0, 2, 8, C2D_Color32(255, 255, 255, 255));

        C2D_TargetClear(bottom, C2D_Color32(50, 50, 55, 255));
        C2D_SceneBegin(bottom);
        char s[256];
        snprintf(s, sizeof(s), "%s - %s\nBlock: %s (%d)\n\nCircle Pad: move\nABXY: look\nL: break   R: place\n"
                 "D-pad left/right: block\nD-pad up: %s\nSTART: back to menu",
                 creative ? "Creative" : "Survival", "BlockWorld3D", names[pick], have[pick],
                 creative ? "fly (down: descend)" : "jump");
        C2D_Text t;
        C2D_TextBufClear(tb);
        C2D_TextParse(&t, tb, s);
        C2D_DrawText(&t, C2D_WithColor, 16, 16, 0, 0.55f, 0.55f, C2D_Color32(255, 255, 255, 255));
        C2D_DrawRectSolid(270, 20, 0, 30, 30, C2D_Color32(rgb[pick][0], rgb[pick][1], rgb[pick][2], 255));
        C3D_FrameEnd(0);
    }
    C3D_FrameBegin(C3D_FRAME_SYNCDRAW); // wait for the GPU before freeing
    C3D_FrameEnd(0);
    C2D_Prepare();
    shaderProgramFree(&program);
    DVLB_Free(dvlb);
    linearFree(vbo);
    C2D_TextBufDelete(tb);
    osSetSpeedupEnable(false);
}
