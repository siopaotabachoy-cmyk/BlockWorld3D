#pragma once
// The Nether and its portals. Include after village.h
namespace bw {
const int OBSIDIAN = NEWBLOCK + 5, NETHERRACK = NEWBLOCK + 6, SOULSAND = NEWBLOCK + 7, GLOWSTONE = NEWBLOCK + 8;
static Block otherMap[W][H][D];
static unsigned char otherOff[W][H][D]; // the dimension you are not in
static float portalHome[3]; // where you come back to in the normal world

static void swapDimension() {
    std::swap_ranges(&map[0][0][0], &map[0][0][0] + W * H * D, &otherMap[0][0][0]);
    std::swap_ranges(&off[0][0][0], &off[0][0][0] + W * H * D, &otherOff[0][0][0]);
    inNether = !inNether;
}
static void generateNether(unsigned seed) { // writes into map
    memset(map, 0, sizeof(map));
    memset(off, 0, sizeof(off));
    for (int x = 0; x < W; x++)
        for (int z = 0; z < D; z++) {
            float fx = (x % 8) / 8.0f, fz = (z % 8) / 8.0f;
            int gx = x / 8, gz = z / 8;
            float a = rnd(gx, gz, seed + 200) * (1 - fx) + rnd(gx + 1, gz, seed + 200) * fx;
            float b = rnd(gx, gz + 1, seed + 200) * (1 - fx) + rnd(gx + 1, gz + 1, seed + 200) * fx;
            float n = a * (1 - fz) + b * fz;
            int floorTop = 4 + (int)(n * 8), roof = H - 2 - (int)(rnd(x / 3, z / 3, seed + 201) * 3);
            bool soul = rnd(x / 5, z / 5, seed + 202) < 0.15f;
            for (int y = 0; y <= floorTop; y++) map[x][y][z] = soul && y == floorTop ? SOULSAND : NETHERRACK;
            for (int y = roof; y < H; y++) map[x][y][z] = NETHERRACK;
            if (rnd(x / 2, z / 2, seed + 203) < 0.03f) map[x][roof - 1][z] = GLOWSTONE;
        }
}
static void netherPath(char *out, size_t size, unsigned seed) {
    snprintf(out, size, "sdmc:/3ds/BlockWorld3D/w%u.nether", seed);
}
// call while you are in the normal world
static void loadNether(unsigned seed) {
    char path[64];
    netherPath(path, sizeof(path), seed);
    bool ok = false;
    if (FILE *f = fopen(path, "rb")) {
        fseek(f, 0, SEEK_END);
        bool prev = ftell(f) == 2L * PREV * H * PREV; // saved before the world got bigger
        rewind(f);
        if (prev) { // make a new Nether, then put the old one back in its corner
            swapDimension();
            generateNether(seed);
            swapDimension();
            static unsigned char old[PREV][H][PREV];
            for (int pass = 0; pass < 2; pass++) // blocks, then their switches
                if (fread(old, sizeof(old), 1, f) == 1)
                    for (int x = 0; x < PREV; x++)
                        for (int y = 0; y < H; y++)
                            for (int z = 0; z < PREV; z++) {
                                if (pass) otherOff[x][y][z] = old[x][y][z];
                                else otherMap[x][y][z] = old[x][y][z];
                            }
            ok = true;
        } else {
            ok = readBytes(f, otherMap, 0) && fread(otherOff, sizeof(otherOff), 1, f) == 1;
            u32 high = 0;
            if (ok && fread(&high, sizeof(high), 1, f) == 1 && high == HIGHMAGIC) readBytes(f, otherMap, 8);
        }
        fclose(f);
    }
    if (ok) return;
    swapDimension();
    generateNether(seed);
    swapDimension();
}
static void saveNether(unsigned seed) {
    char path[64];
    netherPath(path, sizeof(path), seed);
    if (FILE *f = fopen(path, "wb")) {
        writeBytes(f, otherMap, 0);
        fwrite(otherOff, sizeof(otherOff), 1, f);
        fwrite(&HIGHMAGIC, sizeof(HIGHMAGIC), 1, f);
        writeBytes(f, otherMap, 8);
        fclose(f);
    }
}
// lights an obsidian frame with a 2 wide, 3 tall hole that touches (hx, hy, hz). corners don't matter
static bool lightPortal(int hx, int hy, int hz) {
    for (int axis = 0; axis < 2; axis++) { // 0: the frame runs along x, 1: along z
        int ax = axis == 0, az = axis == 1;
        for (int side = -2; side <= 2; side++)
            for (int low = hy - 3; low <= hy + 1; low++) {
                int x = hx + side * ax, z = hz + side * az;
                bool fits = true, touches = false;
                for (int i = -1; i <= 2 && fits; i++)
                    for (int j = -1; j <= 3 && fits; j++) {
                        bool edgeSide = i == -1 || i == 2, edgeUp = j == -1 || j == 3;
                        if (edgeSide && edgeUp) continue;
                        int cx = x + i * ax, cy = low + j, cz = z + i * az, b = get(cx, cy, cz);
                        if (edgeSide || edgeUp) {
                            fits = b == OBSIDIAN;
                            touches = touches || (cx == hx && cy == hy && cz == hz);
                        } else fits = b == AIR && cy < H;
                    }
                if (!fits || !touches) continue;
                for (int i = 0; i < 2; i++)
                    for (int j = 0; j < 3; j++) map[x + i * ax][low + j][z + i * az] = PORTAL;
                return true;
            }
    }
    return false;
}
// a frame or portal block was broken: the portal around it goes out
static void breakPortal(int x, int y, int z) {
    for (int dx = -3; dx <= 3; dx++)
        for (int dy = -4; dy <= 4; dy++)
            for (int dz = -3; dz <= 3; dz++)
                if (get(x + dx, y + dy, z + dz) == PORTAL) map[x + dx][y + dy][z + dz] = AIR;
}
// the way back: a lit portal in the Nether at the same spot as yours
static void buildNetherPortal(int x, int z) {
    const int y = 11;
    if (map[x][y][z] == PORTAL) return; // already there
    for (int i = -2; i <= 3; i++)
        for (int k = -2; k <= 2; k++) {
            map[x + i][y - 1][z + k] = NETHERRACK;
            for (int j = 0; j <= 4; j++) map[x + i][y + j][z + k] = AIR;
        }
    for (int i = -1; i <= 2; i++)
        for (int j = -1; j <= 3; j++)
            off[x + i][y + j][z] = 0, map[x + i][y + j][z] = i == -1 || i == 2 || j == -1 || j == 3 ? OBSIDIAN : PORTAL;
}
// moves p to the other dimension. p is where you stand in a portal
static void usePortal(float *p) {
    if (inNether) {
        swapDimension();
        memcpy(p, portalHome, sizeof(portalHome));
        return;
    }
    memcpy(portalHome, p, sizeof(portalHome));
    int x = (int)p[0], z = (int)p[2];
    x = x < 3 ? 3 : x > W - 5 ? W - 5 : x;
    z = z < 3 ? 3 : z > D - 4 ? D - 4 : z;
    swapDimension();
    buildNetherPortal(x, z);
    p[0] = x + 1.0f; p[1] = 11; p[2] = z + 0.5f;
}
}
