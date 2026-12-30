#pragma once
// Treasure map: the first chest you open holds a map to a chest hidden in a cave.
// Include after world.h has defined the bw world, after xp.h and diamonds.h

namespace bw {
static struct { int has, x, y, z, found; } hunt;

static void huntPath(char *out, size_t n, unsigned seed) { snprintf(out, n, "sdmc:/3ds/BlockWorld3D/w%u.treasure", seed); }
static void saveHunt(unsigned seed) {
    char path[64]; huntPath(path, sizeof(path), seed);
    if (FILE *f = fopen(path, "wb")) { fwrite(&hunt, sizeof(hunt), 1, f); fclose(f); }
}
// puts the chest back if the world was not saved since the map was found
static bool placeHunt() {
    if (!hunt.has || hunt.found || map[hunt.x][hunt.y][hunt.z] != AIR) return false;
    map[hunt.x][hunt.y][hunt.z] = CHEST;
    off[hunt.x][hunt.y][hunt.z] = 0;
    return true;
}
static void loadHunt(unsigned seed) {
    memset(&hunt, 0, sizeof(hunt));
    char path[64]; huntPath(path, sizeof(path), seed);
    if (FILE *f = fopen(path, "rb")) {
        if (fread(&hunt, sizeof(hunt), 1, f) != 1 || hunt.x < 0 || hunt.x >= W || hunt.y < 1 || hunt.y >= H || hunt.z < 0 || hunt.z >= D)
            memset(&hunt, 0, sizeof(hunt));
        fclose(f);
    }
    placeHunt();
}
// a dry floor with headroom inside one of the three caves
static bool hideHunt(unsigned seed) {
    const int cave[3][3] = {{W - 20, 20, 5}, {20, 20, 4}, {18, 68, 4}};
    for (int i = 0; i < 3; i++) {
        const int *c = cave[(seed + i) % 3];
        for (int r = 9; r >= 0; r--)
            for (int x = c[0] - r; x <= c[0] + r; x++)
                for (int z = c[1] - r; z <= c[1] + r; z++)
                    for (int y = c[2] - 1; y <= c[2] + 6; y++) {
                        if (x < 0 || z < 0 || x >= W || z >= D || y < 1 || y + 1 >= H) continue;
                        if (map[x][y][z] != AIR || map[x][y + 1][z] != AIR || !isCube(map[x][y - 1][z]) || !inCave(x, y, z)) continue;
                        hunt = {1, x, y, z, 0};
                        return true;
                    }
    }
    return false;
}
// call when a chest is opened. true if the world changed or msg was set
static bool openHunt(const int *cell, unsigned seed, const float *p, char *msg, size_t n) {
    if (!hunt.has) {
        if (!hideHunt(seed)) return false;
        placeHunt();
        snprintf(msg, n, "You found a treasure map!");
    } else if (!hunt.found && cell[0] == hunt.x && cell[1] == hunt.y && cell[2] == hunt.z) {
        hunt.found = 1;
        gems.diamonds += 10;
        saveGems();
        dropXp(p[0], p[1] + 1.5f, p[2], 40);
        snprintf(msg, n, "Treasure! +10 diamonds");
    } else return false;
    saveHunt(seed);
    playSfx(SFX_COIN);
    return true;
}
// every few seconds, says which way to go
static bool tickHunt(float dt, const float *p, float yaw, char *msg, size_t n) {
    static float wait = 0;
    if (!hunt.has || hunt.found || (wait += dt) < 6) return false;
    wait = 0;
    bool back = placeHunt();
    float dx = hunt.x + 0.5f - p[0], dz = hunt.z + 0.5f - p[2];
    float ahead = dx * sinf(yaw) + dz * cosf(yaw), side = dx * cosf(yaw) - dz * sinf(yaw);
    const char *way = fabsf(ahead) >= fabsf(side) ? (ahead > 0 ? "ahead" : "behind") : (side > 0 ? "right" : "left");
    snprintf(msg, n, "Treasure: %d blocks %s%s", (int)sqrtf(dx * dx + dz * dz), way, p[1] > hunt.y + 4 ? ", below" : "");
    return back;
}
}
