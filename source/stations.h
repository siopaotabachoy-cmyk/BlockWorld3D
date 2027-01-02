#pragma once
// Crafting table and furnace. They are a plank or stone block with a mark in "off"
// (plank + 1 = table, stone + 2 = furnace, obsidian + 1 = enchanting table), so old world saves stay as they are.
namespace bw {

enum { NOSTATION, CRAFT_TABLE, FURNACE, ENCHANT_TABLE, BREW_STAND };
const int BREW_MARK = 200; // stone + 200 = brewing stand
const int ENCHANT_BLOCK = NEWBLOCK + 5; // obsidian
static bool stationDirty = false; // the world needs redrawing
static int stationAt(int x, int y, int z) {
    if (x < 0 || y < 0 || z < 0 || x >= W || y >= H || z >= D) return NOSTATION;
    if (map[x][y][z] == PLANK && off[x][y][z] == 1) return CRAFT_TABLE;
    if (map[x][y][z] == STONE && off[x][y][z] == 2) return FURNACE;
    if (map[x][y][z] == ENCHANT_BLOCK && off[x][y][z] == 1) return ENCHANT_TABLE;
    if (map[x][y][z] == STONE && off[x][y][z] == BREW_MARK) return BREW_STAND;
    return NOSTATION;
}
// puts one on the ground two blocks in front of you
static bool placeStation(const float *pos, float yaw, int kind) {
    for (int far = 2; far <= 3; far++)
        for (int up : {0, 1, -1}) {
            int x = (int)floorf(pos[0] + sinf(yaw) * far), y = (int)floorf(pos[1] + 0.1f) + up, z = (int)floorf(pos[2] + cosf(yaw) * far);
            if (x < 0 || z < 0 || x >= W || z >= D || y < 1 || y >= H || map[x][y][z] != AIR || !isCube(get(x, y - 1, z))) continue;
            map[x][y][z] = kind == CRAFT_TABLE ? PLANK : kind == FURNACE || kind == BREW_STAND ? STONE : ENCHANT_BLOCK;
            off[x][y][z] = kind == FURNACE ? 2 : kind == BREW_STAND ? BREW_MARK : 1;
            stationDirty = true;
            return true;
        }
    return false;
}
// the picture on one face of the block, in 1/16ths
static void stationFace(Vtx *v, int &n, int kind, const int *cell, int axis, int dir) {
    struct Part { int x, y, w, h; u8 r, g, b, lamp; };
    static const Part top[] = {{1,1,14,14,196,150,92,0}, {1,5,14,1,92,62,36,0}, {1,10,14,1,92,62,36,0}, {5,1,1,14,92,62,36,0}, {10,1,1,14,92,62,36,0}};
    static const Part side[] = {{0,13,16,3,110,76,44,0}, {2,4,2,7,90,62,38,0}, {1,9,4,3,160,160,168,0}, {10,3,1,8,160,160,168,0}, {9,9,3,3,160,160,168,0}};
    static const Part oven[] = {{1,13,14,1,78,78,84,0}, {3,2,10,7,28,24,24,0}, {4,10,8,2,28,24,24,0}, {4,2,8,2,255,130,20,255}, {5,4,2,2,255,200,40,255}, {9,4,2,1,255,200,40,255}};
    static const Part lid[] = {{2,2,12,12,96,96,104,0}, {4,4,8,8,128,128,136,0}};
    static const Part cloth[] = {{1,1,14,14,170,36,52,0}, {3,3,10,10,128,22,40,0}, {4,5,8,6,236,226,200,255}, {7,5,2,6,120,90,60,0}, {0,0,3,3,100,220,215,255}, {13,13,3,3,100,220,215,255}};
    static const Part rune[] = {{0,12,16,4,170,36,52,0}, {0,11,16,1,232,186,70,0}, {3,4,3,4,100,220,215,255}, {10,4,3,4,100,220,215,255}, {7,6,2,2,200,120,255,255}};
    static const Part stand[] = {{2,0,12,2,70,70,76,0}, {7,2,2,13,255,190,60,255}, {3,8,10,1,150,150,158,0}, {2,3,3,5,230,60,90,255}, {11,3,3,5,80,170,240,255}};
    static const Part cap[] = {{3,3,10,10,70,70,76,0}, {6,6,4,4,255,190,60,255}};
    const Part *part = kind == BREW_STAND ? (axis == 1 ? cap : stand) : kind == ENCHANT_TABLE ? (axis == 1 ? cloth : rune) : kind == CRAFT_TABLE ? (axis == 1 ? top : side) : (axis == 1 ? lid : oven);
    const int parts = kind == BREW_STAND ? (axis == 1 ? 2 : 5) : kind == ENCHANT_TABLE ? (axis == 1 ? 6 : 5) : kind == CRAFT_TABLE ? 5 : axis == 1 ? 2 : 6;
    if (axis == 1 && !dir) return; // nobody sees the bottom
    const float u = (23 % 4 * 16 + 8) / 64.0f, tv = 1 - (23 / 4 * 16 + 8) / 512.0f; // the white tile
    const int uv[6][2] = {{0, 0}, {1, 0}, {1, 1}, {0, 0}, {1, 1}, {0, 1}};
    const int across = axis == 0 ? 2 : 0, up = axis == 1 ? 2 : 1;
    if (kind == CRAFT_TABLE && cocoOn()) {
        const unsigned *art = axis == 1 ? coTop : axis == 2 ? coFront : coSide;
        for (int row = 0; row < 16; row++)
            for (int col = 0, len = 1; col < 16; col += len) { // one quad for each run of one color
                const unsigned c = art[row * 16 + col];
                for (len = 1; col + len < 16 && art[row * 16 + col + len] == c; len++) {}
                const int y0 = axis == 1 ? row : 15 - row;
                for (int q = 0; q < 6; q++) {
                    float p[3] = {(float)cell[0], (float)cell[1], (float)cell[2]};
                    p[axis] += dir ? 1.003f : -0.003f;
                    p[across] += (col + uv[q][0] * len) / 16.0f;
                    p[up] += (y0 + uv[q][1]) / 16.0f;
                    v[n++] = {p[0], p[1], p[2], u, tv, (u8)c, (u8)(c >> 8), (u8)(c >> 16), 0};
                }
            }
        return;
    }
    for (int i = 0; i < parts; i++) {
        const Part &a = part[i];
        const float lift = 0.003f + i * 0.0006f; // later parts lie on top of earlier ones
        for (int q = 0; q < 6; q++) {
            float p[3] = {(float)cell[0], (float)cell[1], (float)cell[2]};
            p[axis] += dir ? 1 + lift : -lift;
            p[across] += (a.x + uv[q][0] * a.w) / 16.0f;
            p[up] += (a.y + uv[q][1] * a.h) / 16.0f;
            v[n++] = {p[0], p[1], p[2], u, tv, a.r, a.g, a.b, a.lamp};
        }
    }
}
}
