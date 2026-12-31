#pragma once
// Worlds from the Market. Include in world.h after map, off, rnd and the block names
static void skyTree(int x, int y, int z) {
    for (int dx = -2; dx <= 2; dx++)
        for (int dz = -2; dz <= 2; dz++)
            for (int dy = 3; dy <= 4; dy++)
                if (abs(dx) + abs(dz) < 4) map[x + dx][y + dy][z + dz] = LEAF;
    map[x][y + 5][z] = LEAF;
    for (int dy = 0; dy < 4; dy++) map[x][y + dy][z] = WOOD;
}
static void skyIsland(int cx, int y, int cz, int r, int top) {
    for (int dx = -r; dx <= r; dx++)
        for (int dz = -r; dz <= r; dz++)
            for (int d = 0; d < 3; d++)
                if (dx * dx + dz * dz <= (r - d) * (r - d))
                    map[cx + dx][y - d][cz + dz] = d == 0 ? top : d == 1 && top == GRASS ? DIRT : STONE;
}
// 1 = one block, 2 = sky islands, 3 = ocean island
static void generateSky(unsigned seed) {
    const int cx = W / 2, cz = D / 2;
    if (skyKind == 1) map[cx][10][cz] = GRASS;
    else if (skyKind == 2) {
        skyIsland(cx, 10, cz, 4, GRASS);
        skyTree(cx - 3, 11, cz);
        skyIsland(cx + 14, 9, cz + 4, 3, SAND);
        skyIsland(cx - 6, 12, cz + 14, 3, GRASS);
        skyTree(cx - 6, 13, cz + 14);
    } else {
        for (int x = 0; x < W; x++)
            for (int z = 0; z < D; z++)
                for (int y = 0; y < 6; y++) map[x][y][z] = y < 2 ? SAND : WATER;
        skyIsland(cx, 6, cz, 6, SAND);
        for (int y = 0; y < 4; y++) skyIsland(cx, y + 2, cz, 3, SAND);
        skyIsland(cx, 6, cz, 4, GRASS);
        skyTree(cx + 3, 7, cz + 2);
    }
}
// the next thing to appear on the one block: new kinds unlock as you go
static int oneBlockNext(unsigned seed) {
    char path[64];
    snprintf(path, sizeof(path), "sdmc:/3ds/BlockWorld3D/w%u.one", seed);
    int broken = 0;
    if (FILE *f = fopen(path, "r")) {
        if (fscanf(f, "%d", &broken) != 1) broken = 0;
        fclose(f);
    }
    broken++;
    if (FILE *f = fopen(path, "w")) {
        fprintf(f, "%d\n", broken);
        fclose(f);
    }
    static const int pool[10] = {GRASS, DIRT, WOOD, LEAF, WOOD, STONE, SAND, STONE, NEWBLOCK, NEWBLOCK + 1}; // cobble, gravel
    return pool[rand() % (broken < 20 ? 4 : broken < 50 ? 7 : 10)];
}
