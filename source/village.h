#pragma once
// A village with farms, and villagers who trade with diamonds. Include after world.h has the world and mobs.h
namespace bw {
static int villageX = -1, villageZ = -1; // middle of the open world's village, -1 = none

static void vput(int x, int y, int z, int t) {
    if (x < 0 || z < 0 || y < 0 || x >= W || z >= D || y >= H) return;
    map[x][y][z] = t;
    off[x][y][z] = 0;
}
// a 5 x 5 house. side: which wall has the door, 0 east, 1 west, 2 front (-z)
static void villageHouse(int x, int g, int z, int side) {
    for (int i = 0; i < 5; i++)
        for (int k = 0; k < 5; k++) {
            bool wall = i == 0 || i == 4 || k == 0 || k == 4, corner = (i == 0 || i == 4) && (k == 0 || k == 4);
            vput(x + i, g, z + k, PLANK);
            for (int y = 1; wall && y <= 3; y++) vput(x + i, g + y, z + k, corner ? LOGP : PLANK);
            if (wall && !corner && (i == 2 || k == 2)) vput(x + i, g + 2, z + k, GLASS);
            vput(x + i, g + 4, z + k, NEWBLOCK); // cobblestone roof
            if (!wall) vput(x + i, g + 5, z + k, NEWBLOCK);
        }
    int dx = side == 0 ? 4 : side == 1 ? 0 : 2, dz = side == 2 ? 0 : 2;
    vput(x + dx, g + 1, z + dz, DOORP);
    vput(x + dx, g + 2, z + dz, DOORP);
    int bx = side == 0 ? 1 : 3;
    vput(x + bx, g + 1, z + 3, BED);
    vput(x + 4 - bx, g + 1, z + 3, LANTERN);
}
// a fenced garden of ripe crops with water down the middle
static void villageFarm(int x, int g, int z, int crop1, int crop2) {
    for (int i = 0; i < 7; i++)
        for (int k = 0; k < 5; k++) {
            if (i == 0 || i == 6 || k == 0 || k == 4) {
                if (!(i == 3 && k == 4)) vput(x + i, g + 1, z + k, FENCEP); // the gap is the way in
            } else if (i == 3) vput(x + i, g, z + k, WATER);
            else {
                vput(x + i, g, z + k, FARMLAND);
                vput(x + i, g + 1, z + k, i < 3 ? crop1 : crop2);
                if (x + i >= 0 && x + i < W && z + k >= 0 && z + k < D) off[x + i][g + 1][z + k] = RIPE;
            }
        }
}
// flattens the ground around (cx, cz) and builds. This replaces whatever was there
static void buildVillage(int cx, int cz) {
    villageX = cx < 11 ? 11 : cx > W - 12 ? W - 12 : cx;
    villageZ = cz < 11 ? 11 : cz > D - 12 ? D - 12 : cz;
    cx = villageX; cz = villageZ;
    int g = H - 1;
    while (g > 0 && !isCube(map[cx][g][cz])) g--;
    g = g < 7 ? 7 : g > H - 10 ? H - 10 : g; // above the lakes, with room for roofs
    for (int x = cx - 10; x <= cx + 10; x++)
        for (int z = cz - 10; z <= cz + 10; z++) {
            for (int y = 1; y < g; y++)
                if (!isCube(get(x, y, z))) vput(x, y, z, DIRT);
            vput(x, g, z, GRASS);
            for (int y = g + 1; y < H; y++) vput(x, y, z, AIR);
        }
    for (int z = cz - 10; z <= cz + 4; z++) vput(cx, g, z, SAND); // paths
    for (int x = cx - 5; x <= cx + 5; x++) vput(x, g, cz, SAND);
    villageHouse(cx - 10, g, cz - 2, 0);
    villageHouse(cx + 6, g, cz - 2, 1);
    villageHouse(cx - 2, g, cz + 5, 2);
    villageFarm(cx - 9, g, cz - 9, CROP, CARROT);
    villageFarm(cx + 3, g, cz - 9, POTATO, TOMATO);
    const int lamp[4][2] = {{-3, -3}, {3, -3}, {-3, 3}, {3, 3}};
    for (auto &l : lamp) { vput(cx + l[0], g + 1, cz + l[1], FENCEP); vput(cx + l[0], g + 2, cz + l[1], LANTERN); }
}
// picks the closest place where nothing has been built or dug, so your work is never replaced
static bool findVillageSpot(const Block (*fresh)[H][D], const float *p) {
    float best = 1e9f;
    for (int cx = 11; cx <= W - 12; cx++)
        for (int cz = 11; cz <= D - 12; cz++) {
            // ahead of where you start is the favorite
            float far = hypotf(cx - p[0], cz - (p[2] + 15));
            if (far >= best || (fabsf(cx - p[0]) < 12 && fabsf(cz - p[2]) < 12)) continue;
            bool same = true;
            for (int x = cx - 10; same && x <= cx + 10; x++)
                for (int y = 0; same && y < H; y++)
                    same = !memcmp(&map[x][y][cz - 10], &fresh[x][y][cz - 10], 21 * sizeof(Block));
            if (same) { best = far; villageX = cx; villageZ = cz; }
        }
    return best < 1e9f;
}
static void loadVillage(unsigned seed) {
    char path[64];
    snprintf(path, sizeof(path), "sdmc:/3ds/BlockWorld3D/w%u.village", seed);
    villageX = villageZ = -1;
    if (FILE *f = fopen(path, "r")) {
        if (fscanf(f, "%d %d", &villageX, &villageZ) != 2) villageX = villageZ = -1;
        fclose(f);
    }
}
static void saveVillage(unsigned seed) {
    char path[64];
    snprintf(path, sizeof(path), "sdmc:/3ds/BlockWorld3D/w%u.village", seed);
    if (FILE *f = fopen(path, "w")) {
        fprintf(f, "%d %d\n", villageX, villageZ);
        fclose(f);
    }
}
static bool isVillager(int type) { return type == FARMER || type == PEDDLER; }
// keeps 2 farmers, 2 builders, a peddler, an enchanter, a fisherman and a plain villager around, and now and then a baby is born
static void keepVillagers(const float *p) {
    if (villageX < 0 || hypotf(p[0] - villageX, p[2] - villageZ) > 20) return;
    int farmers = 0, peddlers = 0, enchanters = 0, plain = 0, fishers = 0, builders = 0, golems = 0, all = 0, babies = 0, parents = 0;
    int mum = -1;
    static u64 golemAt = 0, babyAt = 0; // a lost golem comes back after a minute
    for (int i = 0; i < MAXMOB; i++) {
        Mob &m = mobs[i];
        if (!m.alive || (!isVillager(m.type) && m.type != IRONGOLEM)) continue;
        if (m.type == IRONGOLEM) golems++, golemAt = osGetTime() + 60000;
        else {
            all++;
            if (m.baby > 0) babies++;
            else {
                parents++, mum = i;
                if (m.job == 1) enchanters++;
                else if (m.job == 2) plain++;
                else if (m.job == 3) fishers++;
                else if (m.job == 4) builders++;
                else (m.type == FARMER ? farmers : peddlers)++;
            }
        }
    }
    if (!babyAt) babyAt = osGetTime() + 60000;
    const bool birth = parents >= 2 && !babies && all < 10 && osGetTime() >= babyAt;
    const bool needGolem = !golems && osGetTime() >= golemAt;
    int type, job = 0;
    if (peddlers < 1) type = PEDDLER;
    else if (farmers < 2) type = FARMER;
    else if (enchanters < 1) type = PEDDLER, job = 1;
    else if (plain < 1) type = FARMER, job = 2;
    else if (fishers < 1) type = PEDDLER, job = 3;
    else if (builders < 2) type = FARMER, job = 4;
    else if (birth) type = FARMER, job = rand() % 2 ? 2 : 0;
    else if (needGolem) type = IRONGOLEM;
    else return;
    const bool baby = birth && farmers >= 2 && peddlers >= 1 && enchanters >= 1 && plain >= 1 && fishers >= 1 && builders >= 2;
    float x = villageX + 0.5f + rand() % 5 - 2, z = villageZ + 0.5f + rand() % 5 - 2;
    if (baby) x = mobs[mum].x, z = mobs[mum].z; // born next to a grown-up
    int y = H - 1;
    while (y > 0 && !isCube(get((int)x, y, (int)z))) y--;
    if (baby) y = (int)mobs[mum].y - 1;
    if (blocked(x, y + 1.01f, z)) return;
    bool room = false; // villagers come before fish: make space if the world is full
    for (const Mob &m : mobs) room = room || !m.alive;
    for (int i = 0; i < MAXMOB && !room; i++)
        if (swims(mobs[i].type)) mobs[i].alive = false, room = true;
    for (int i = 0; i < MAXMOB; i++)
        if (!mobs[i].alive) {
            mobs[i] = {true, type, x, y + 1.01f, z, 0, (rand() % 628) / 100.0f, 1, 0, mobHp[type]};
            mobs[i].job = job;
            if (baby) mobs[i].baby = 180, babyAt = osGetTime() + 180000;
            return;
        }
}
// is the straight walk from the golem to (tx, tz) free of walls, fences and posts?
static bool golemCanWalk(const Mob &m, float tx, float tz) {
    const float dx = tx - m.x, dz = tz - m.z, far = hypotf(dx, dz);
    for (float t = 0.4f; t < far; t += 0.4f)
        if (blocked(m.x + dx * t / far, m.y + 0.05f, m.z + dz * t / far)) return false;
    return true;
}
// Villagers, and the iron golem when it has no monster to chase, walk from spot to spot all over the village
static void villageWalk(float dt) {
    if (villageX < 0) return;
    // places to visit, counted from the middle of the village
    static const float spot[][2] = {{0, -8}, {0, -4.5f}, {0, 0}, {-4.5f, 0}, {4.5f, 0}, {0, 3}, {-7, -3.5f}, {7, -3.5f},
                                    {-8, 4}, {8, 4}, {-5, 7}, {5, 7}, {-9, 9}, {9, 9}};
    const int spots = sizeof(spot) / sizeof(spot[0]);
    static float toX[MAXMOB], toZ[MAXMOB], left[MAXMOB];
    for (int i = 0; i < MAXMOB; i++) {
        Mob &m = mobs[i];
        if (!m.alive || (!isVillager(m.type) && m.type != IRONGOLEM)) { left[i] = 0; continue; }
        bool fighting = false; // same reach as its attack in updateMobs
        for (const Mob &o : mobs)
            if (m.type == IRONGOLEM && o.alive && hostile(o.type) && o.type != CREEPER && fabsf(o.y - m.y) < 2.5f &&
                (o.x - m.x) * (o.x - m.x) + (o.z - m.z) * (o.z - m.z) < 100) fighting = true;
        if (fighting) { left[i] = 0; continue; }
        left[i] -= dt;
        if (left[i] <= 0 || hypotf(toX[i] - m.x, toZ[i] - m.z) < 0.8f) {
            const int first = rand() % spots;
            for (int k = 0; k < spots; k++) {
                const float *s = spot[(first + k) % spots];
                const float x = villageX + 0.5f + s[0], z = villageZ + 0.5f + s[1];
                if (hypotf(x - m.x, z - m.z) < 4 || !golemCanWalk(m, x, z)) continue;
                toX[i] = x, toZ[i] = z, left[i] = 25;
                break;
            }
            if (left[i] <= 0) { // boxed in: try any direction for a moment
                const float a = (rand() % 628) / 100.0f;
                toX[i] = m.x + sinf(a) * 4, toZ[i] = m.z + cosf(a) * 4, left[i] = 2;
            }
        }
        m.yaw = atan2f(toX[i] - m.x, toZ[i] - m.z);
    }
}
// now and then a villager nearby says "hmm"
static void villagerChatter(float dt, const float *p) {
    static float wait = 5;
    if ((wait -= dt) > 0) return;
    wait = 6 + rand() % 7; // 6 to 12 seconds
    for (int i = 0; i < MAXMOB; i++)
        if (mobs[i].alive && isVillager(mobs[i].type) && hypotf(p[0] - mobs[i].x, p[2] - mobs[i].z) < 8) {
            playSfx(SFX_VILLAGER);
            return;
        }
}
// ---- builder villagers: pick a house, lead them to a spot, say "Here", and they build it ----
struct HouseDesign { const char *name; int w, d; int floor, wall, corner, roof; };
static const HouseDesign houses[4] = { // sizes are across and front to back
    {"Wooden cottage", 5, 5, PLANK, PLANK, LOGP, NEWBLOCK},
    {"Big stone house", 7, 7, PLANK, NEWBLOCK, LOGP, PLANK},
    {"Pink blossom house", 7, 5, PLANKP, PLANKP, LOGP, LEAFP},
    {"Glass house", 5, 7, PLANK, GLASS, REDWOOD, PLANK}};
struct Brick { short x, y, z; int type; };
static Brick bricks[420];
static int brickCount = 0, brickNext = 0, housePick = 0, doorStep[3];
static int houseDir[2]; // which way "into the house" goes (x, z)
static bool natural(int t) { return t == AIR || t == GRASS || t == DIRT || t == SAND || t == STONE; }
// lays out the chosen house in front of you, door toward you. false = something is in the way
static bool planHouse(const float *p, float yaw) {
    const HouseDesign &h = houses[housePick];
    const float sx = sinf(yaw), sz = cosf(yaw);
    const int fx = fabsf(sx) > fabsf(sz) ? (sx > 0 ? 1 : -1) : 0, fz = fx ? 0 : (sz > 0 ? 1 : -1);
    const int px = (int)floorf(p[0]), pz = (int)floorf(p[2]);
    int g = (int)floorf(p[1] - 0.1f);
    while (g > 0 && !isCube(get(px, g, pz))) g--;
    if (g < 1 || g + 6 >= H) return false;
    auto wx = [&](int u, int v) { return px + fx * (v + 2) - fz * (u - h.w / 2); };
    auto wz = [&](int u, int v) { return pz + fz * (v + 2) + fx * (u - h.w / 2); };
    for (int u = 0; u < h.w; u++)
        for (int v = 0; v < h.d; v++) {
            const int x = wx(u, v), z = wz(u, v);
            if (x < 1 || z < 1 || x >= W - 1 || z >= D - 1 || !natural(get(x, g, z))) return false;
            for (int y = g + 1; y <= g + 5; y++) {
                const int t = get(x, y, z);
                if (t != AIR && t != ROSE && t != DAISY) return false;
            }
        }
    brickCount = brickNext = 0;
    auto add = [&](int u, int y, int v, int type) { bricks[brickCount++] = {(short)wx(u, v), (short)(g + y), (short)wz(u, v), type}; };
    const int door = h.w / 2, side = h.d / 2;
    for (int y = 0; y <= 5; y++) // from the ground up
        for (int u = 0; u < h.w; u++)
            for (int v = 0; v < h.d; v++) {
                const bool edgeU = u == 0 || u == h.w - 1, edgeV = v == 0 || v == h.d - 1, wall = edgeU || edgeV, corner = edgeU && edgeV;
                if (y == 0) add(u, 0, v, h.floor);
                else if (y <= 3 && wall) {
                    const bool window = y == 2 && !corner && (edgeU ? v == side : u == 1 || u == h.w - 2);
                    add(u, y, v, v == 0 && u == door && y <= 2 ? DOORP : corner ? h.corner : window ? GLASS : h.wall);
                } else if (y == 4 && wall) add(u, 4, v, h.roof);
                else if (y == 5 && !wall) add(u, 5, v, h.roof);
            }
    // furniture
    add(1, 1, h.d - 2, BED);
    add(h.w - 2, 1, h.d - 2, LANTERN);
    if (h.w >= 7 || h.d >= 7) add(h.w - 2, 1, 1, TABLE), add(1, 1, 1, SHELF);
    doorStep[0] = wx(door, -1), doorStep[1] = g + 1, doorStep[2] = wz(door, -1);
    houseDir[0] = fx, houseDir[1] = fz;
    return true;
}
// walk toward a spot, stepping up blocks. returns true when there
static bool builderStep(Mob &m, float tx, float tz, float dt, float near) {
    const float dx = tx - m.x, dz = tz - m.z, far = hypotf(dx, dz);
    m.rest = 1; // updateMobs leaves the walking to us (it still does the falling)
    if (far <= near) { m.stride = 0; return true; }
    const float go = 2.6f * dt < far ? 2.6f * dt : far, nx = m.x + dx / far * go, nz = m.z + dz / far * go;
    m.yaw = atan2f(dx, dz);
    if (!blocked(nx, m.y, nz)) m.x = nx, m.z = nz;
    else if (!blocked(nx, m.y + 1.05f, nz)) m.x = nx, m.z = nz, m.y += 1.05f, m.vy = 0;
    m.stride = fmodf(m.stride + dt * 8, 6.2832f);
    return false;
}
// call after villagerWork
static void builderWork(float dt, const float *p, bool &dirty, char *msg, size_t len) {
    static float lost[MAXMOB], tick = 0, stuck = 0;
    static int last = 0;
    if (last != buildState) last = buildState, stuck = 0;
    bool ready = true;
    int n = 0;
    for (int i = 0; i < MAXMOB; i++) {
        Mob &m = mobs[i];
        if (!m.alive || m.type != FARMER || m.job != 4) continue;
        m.kept = true; // they stay with you, however far you take them
        if (!buildState) continue;
        const int side = n++ ? 1 : -1;
        if (buildState == 1) { // follow you
            const bool near = builderStep(m, p[0], p[2], dt, 2.2f + n * 0.6f);
            lost[i] = !near && hypotf(p[0] - m.x, p[2] - m.z) > 8 ? lost[i] + dt : 0;
            if (lost[i] > 4 || hypotf(p[0] - m.x, p[2] - m.z) > 22) m.x = p[0], m.y = p[1] + 0.1f, m.z = p[2], m.vy = 0, lost[i] = 0; // catch up
        } else { // stand on either side of the door
            const float tx = doorStep[0] + 0.5f - houseDir[1] * side, tz = doorStep[2] + 0.5f + houseDir[0] * side;
            if (!builderStep(m, tx, tz, dt, 0.3f)) {
                ready = false;
                if (stuck > 8) m.x = tx, m.y = doorStep[1] + 0.1f, m.z = tz, m.vy = 0;
            } else {
                m.yaw = atan2f((float)houseDir[0], (float)houseDir[1]);
                if (buildState == 3) m.stride = fmodf(osGetTime() / 90.0f + i, 6.2832f), m.peek = 0.3f, m.lookTilt = 0.4f; // busy hammering
            }
        }
    }
    if (!n) return;
    if (buildState == 2) {
        stuck += dt;
        if (ready) buildState = 3, tick = 0;
    } else if (buildState == 3 && (tick += dt) > 0.6f) {
        tick = 0;
        for (int placed = 0; placed < 4 && brickNext < brickCount; placed++) {
            const Brick &b = bricks[brickNext];
            if (fabsf(p[0] - b.x - 0.5f) < 0.8f && fabsf(p[2] - b.z - 0.5f) < 0.8f && b.y > p[1] - 0.9f && b.y < p[1] + 1.8f) {
                snprintf(msg, len, "Builder: please step out of the way!");
                break;
            }
            const int there = get(b.x, b.y, b.z);
            // never replace anything you put there yourself
            if (natural(there) || there == ROSE || there == DAISY) vput(b.x, b.y, b.z, b.type), dirty = true;
            brickNext++;
        }
        if (dirty) playSfx(SFX_PLACE);
        if (brickNext >= brickCount) {
            buildState = 0;
            snprintf(msg, len, "Builder: your house is done!");
            playSfx(SFX_VILLAGER);
            if (villageX >= 0) // walk home
                for (Mob &m : mobs)
                    if (m.alive && m.type == FARMER && m.job == 4) {
                        int y = H - 1;
                        while (y > 0 && !isCube(get(villageX, y, villageZ - 3))) y--;
                        m.x = villageX + 0.5f, m.z = villageZ - 2.5f, m.y = y + 1.05f, m.vy = 0, m.rest = 0;
                    }
        }
    }
}
// At night and in the rain each villager walks to a house, goes in and dozes by the bed.
// Uses rest > 0 as "stand still" and fuse as "how long have I been walking home".
static void villagerRoutine(float dt, bool sleepTime, bool &doorMoved) {
    if (villageX < 0) return;
    // door of each house, and which way is outside (same places as buildVillage)
    static const int house[3][4] = {{-6, 0, 1, 0}, {6, 0, -1, 0}, {0, 5, 0, -1}};
    static bool opened[3] = {false, false, false};
    bool need[3] = {false, false, false};
    int n = 0;
    for (int i = 0; i < MAXMOB; i++) {
        Mob &m = mobs[i];
        if (!m.alive || !isVillager(m.type) || (buildState && m.job == 4)) continue; // builders on a job stay out
        const int h = n++ % 3;
        const float nx = house[h][2], nz = house[h][3];
        const float doorX = villageX + house[h][0] + 0.5f, doorZ = villageZ + house[h][1] + 0.5f;
        const float rx = m.x - doorX, rz = m.z - doorZ;
        const float depth = -(rx * nx + rz * nz), side = fabsf(rx * nz - rz * nx); // depth > 0 is indoors
        const bool inside = depth > 0.45f && depth < 3.5f && side < 1.6f;
        m.rest = 0;
        if (!sleepTime && !inside && !(fabsf(depth) <= 0.45f && side < 0.5f)) { m.fuse = 0; continue; } // out and about
        float to; // where to walk, measured in blocks in from the door
        if (sleepTime) {
            if (depth > 1.3f && inside) { // home: stay, head down
                m.rest = 1;
                m.peek = 1;
                m.fuse = 0;
                continue;
            }
            to = side < 0.2f && depth > -1.3f ? 1.8f : inside ? 1.0f : -1.0f;
        } else to = side < 0.2f ? -2.0f : depth > 0.8f ? 1.0f : depth; // morning: line up, then walk out
        const float tx = doorX - nx * to, tz = doorZ - nz * to;
        m.yaw = atan2f(tx - m.x, tz - m.z);
        if (side < 0.6f && fabsf(depth) < 1.6f) need[h] = true;
        m.fuse += dt;
        if (m.fuse > (bellTime > 0 ? 10 : 25)) { // stuck on a fence or a wall: just put them where they were going
            int y = 1;
            while (y < H - 2 && !isDoor(get((int)floorf(doorX), y, (int)floorf(doorZ)))) y++;
            const float deep = sleepTime ? 1.8f : -1.5f;
            if (y < H - 2) m.x = doorX - nx * deep, m.z = doorZ - nz * deep, m.y = y + 0.05f, m.vy = 0;
            m.fuse = 0;
        }
    }
    for (int h = 0; h < 3; h++) {
        const int x = villageX + house[h][0], z = villageZ + house[h][1];
        for (int y = 1; y < H; y++) {
            if (!isDoor(map[x][y][z])) continue;
            if (need[h] && !off[x][y][z]) off[x][y][z] = 1, opened[h] = true, doorMoved = true;
            else if (!need[h] && opened[h] && off[x][y][z]) off[x][y][z] = 0, doorMoved = true;
        }
        if (!need[h]) opened[h] = false;
    }
}
// colorful reefs on sandy floors. only water turns into coral, so nothing you built is touched
static void growReef(unsigned seed) {
    for (int x = 0; x < W; x++)
        for (int y = 0; y < H; y++)
            for (int z = 0; z < D; z++)
                if (isCoral(map[x][y][z]) || (map[x][y][z] >= NEWBLOCK + 32 && map[x][y][z] < CORAL)) return; // already has some
    int plants = 0;
    for (int x = 0; x < W; x++)
        for (int z = 0; z < D; z++) {
            int y = H - 1;
            while (y > 0 && !map[x][y][z]) y--;
            int depth = 0;
            while (y > 0 && isWet(map[x][y][z])) { y--; depth++; }
            if (depth < 2 || map[x][y][z] != SAND || rnd(x / 3, z / 3, seed + 90) > 0.6f) continue;
            float roll = rnd(x, z, seed + 91);
            int color = (int)(rnd(x / 3, z / 3, seed + 92) * 4.99f);
            if (roll < 0.10f && depth >= 3) { // a little mound of coral blocks, always under water
                int tall = 1 + (roll < 0.04f && depth >= 4);
                for (int k = 1; k <= tall; k++) map[x][y + k][z] = NEWBLOCK + 32 + color;
            } else if (roll < 0.40f && plants < 140) {
                map[x][y + 1][z] = CORAL + color;
                plants++;
            } else if (roll < 0.55f) map[x][y + 1][z] = SEAGRASS;
        }
}
// ---- village jobs: farmers work the fields, the fisherman fishes and sells his catch ----
static int fishBasket = 0; // fish the fisherman has for sale
static bool inFarm(float x, float z) { // inside one of the two fenced fields
    const float dx = fabsf(x - villageX - 0.5f), dz = z - villageZ;
    return dx > 2.5f && dx < 9.5f && dz > -9 && dz < -4;
}
static int villageGround() {
    int g = H - 1;
    while (g > 0 && !isCube(get(villageX, g, villageZ - 9))) g--;
    return g;
}
// a small fishing pond behind the west house. only plain, empty grass is dug
static void villagePond(bool &dirty) {
    const int g = villageGround();
    for (int x = villageX - 9; x <= villageX - 5; x++)
        for (int z = villageZ + 5; z <= villageZ + 9; z++)
            if (get(x, g, z) != GRASS || get(x, g + 1, z) != AIR) return;
    for (int x = villageX - 8; x <= villageX - 6; x++)
        for (int z = villageZ + 6; z <= villageZ + 8; z++) vput(x, g, z, WATER);
    dirty = true;
}
const int VSPAN = 21; // the village is this many blocks across
static int cellX(int c) { return villageX - 10 + c % VSPAN; }
static int cellZ(int c) { return villageZ - 10 + c / VSPAN; }
static int cellAt(float x, float z) {
    const int i = (int)floorf(x) - villageX + 10, k = (int)floorf(z) - villageZ + 10;
    return i < 0 || k < 0 || i >= VSPAN || k >= VSPAN ? -1 : k * VSPAN + i;
}
// searches outward from "from" for the nearest cell that is wanted. next is the first step toward it
template <class F> static int findWay(int from, int g, F wanted, int &next) {
    static short came[VSPAN * VSPAN], line[VSPAN * VSPAN];
    if (from < 0) return -1;
    memset(came, -1, sizeof(came));
    came[from] = from;
    line[0] = from;
    for (int head = 0, tail = 1; head < tail; head++) {
        const int c = line[head];
        if (wanted(c)) {
            next = c;
            while (next != from && came[next] != from) next = came[next];
            return c;
        }
        const int i = c % VSPAN, k = c / VSPAN;
        const int to[4] = {i > 0 ? c - 1 : -1, i < VSPAN - 1 ? c + 1 : -1, k > 0 ? c - VSPAN : -1, k < VSPAN - 1 ? c + VSPAN : -1};
        for (int n : to) {
            if (n < 0 || came[n] >= 0) continue;
            const int under = get(cellX(n), g, cellZ(n));
            if ((!isCube(under) && !isWet(under)) || blocked(cellX(n) + 0.5f, g + 1.05f, cellZ(n) + 0.5f)) continue;
            came[n] = c;
            line[tail++] = n;
        }
    }
    return -1;
}
// puts the bell post in (old villages get one too) and counts down after a ring
static void villageBell(float dt, bool &dirty) {
    if (bellTime > 0) bellTime -= dt;
    bellThere = false;
    if (villageX < 0) return;
    const int x = villageX + 2, z = villageZ + 2, g = villageGround();
    if ((get(x, g, z) == GRASS || get(x, g, z) == SAND) && get(x, g + 1, z) == AIR && get(x, g + 2, z) == AIR) vput(x, g + 1, z, FENCEP), dirty = true;
    if (get(x, g + 1, z) != FENCEP || get(x, g + 2, z) != AIR) return; // you took it down or built over it
    bellThere = true;
    bellAt[0] = x + 0.5f, bellAt[1] = g + 2, bellAt[2] = z + 0.5f;
}
// is the bell (or its post) what you're looking at, close enough to ring?
static bool aimedBell(const float *eye, const float *aim) {
    if (!bellThere) return false;
    for (float t = 0.2f; t < 4.5f; t += 0.1f) {
        const float x = eye[0] + aim[0] * t, y = eye[1] + aim[1] * t, z = eye[2] + aim[2] * t;
        if (fabsf(x - bellAt[0]) < 0.35f && fabsf(z - bellAt[2]) < 0.35f && y > bellAt[1] - 1 && y < bellAt[1] + 0.75f) return true;
        if (isCube(get((int)floorf(x), (int)floorf(y), (int)floorf(z)))) return false; // a wall is in the way
    }
    return false;
}
static void ringBell() {
    bellTime = BELL_SECONDS;
    playSfx(SFX_BELL);
}
// call after villagerRoutine: it takes over from the walking for villagers who have work to do
static void villagerWork(float dt, bool sleepTime, const float *p, bool &dirty, char *msg, size_t len) {
    if (villageX < 0) return;
    static float busy[MAXMOB], wait[MAXMOB], step[MAXMOB];
    static int goal[MAXMOB];
    static bool selling[MAXMOB];
    static int dugFor = -1;
    if (dugFor != villageX * 1000 + villageZ && hypotf(p[0] - villageX, p[2] - villageZ) < 20) dugFor = villageX * 1000 + villageZ, villagePond(dirty);
    const int g = villageGround();
    for (int i = 0; i < MAXMOB; i++) {
        Mob &m = mobs[i];
        const bool farmer = m.type == FARMER && !m.job, fisher = m.type == PEDDLER && m.job == 3;
        if (!m.alive || (!farmer && !fisher) || m.baby > 0) { busy[i] = wait[i] = 0; selling[i] = false; goal[i] = -1; continue; }
        const int from = cellAt(m.x, m.z);
        const bool leaving = sleepTime && inFarm(m.x, m.z); // get out of the field before going home
        if ((sleepTime && !leaving) || m.hurt > 0 || from < 0 || fabsf(m.y - g - 1) > 1.2f) { busy[i] = 0; goal[i] = -1; continue; }
        int next = from, found = -1;
        if (leaving) found = findWay(from, g, [&](int c) { return !inFarm(cellX(c) + 0.5f, cellZ(c) + 0.5f); }, next);
        else if (farmer) {
            auto ripe = [&](int c) { return isCrop(get(cellX(c), g + 1, cellZ(c))) && off[cellX(c)][g + 1][cellZ(c)] >= RIPE; };
            found = findWay(from, g, ripe, next);
            if (found < 0 && inFarm(m.x, m.z)) found = findWay(from, g, [&](int c) { return !inFarm(cellX(c) + 0.5f, cellZ(c) + 0.5f); }, next);
        } else {
            if (fishBasket >= 4 && wait[i] <= 0) selling[i] = true;
            if (selling[i]) { // carry the catch to another villager
                found = findWay(from, g, [&](int c) {
                    for (const Mob &o : mobs)
                        if (&o != &m && o.alive && isVillager(o.type) && o.baby <= 0 && cellAt(o.x, o.z) == c) return true;
                    return false;
                }, next);
                if (found >= 0 && hypotf(cellX(found) + 0.5f - m.x, cellZ(found) + 0.5f - m.z) < 1.3f) {
                    fishBasket -= 2;
                    selling[i] = false;
                    wait[i] = 40; // wait a while before selling again, so some is left for you
                    if (hypotf(p[0] - m.x, p[2] - m.z) < 10) { playSfx(SFX_COIN); snprintf(msg, len, "The fisherman sold 2 fish"); }
                    continue;
                }
            }
            if (found < 0) // a bank beside the pond (the water in the fields doesn't count)
                found = findWay(from, g, [&](int c) {
                    const int x = cellX(c), z = cellZ(c);
                    if (inFarm(x + 0.5f, z + 0.5f) || isWet(get(x, g, z))) return false;
                    return isWet(get(x + 1, g, z)) || isWet(get(x - 1, g, z)) || isWet(get(x, g, z + 1)) || isWet(get(x, g, z - 1));
                }, next);
        }
        if (wait[i] > 0) wait[i] -= dt;
        if (found < 0) { busy[i] = 0; goal[i] = -1; continue; } // nothing to do: just stroll
        if (goal[i] < 0) goal[i] = next;
        m.rest = 1; // we move them ourselves
        m.y = g + 1.001f, m.vy = 0;
        const float tx = cellX(goal[i]) + 0.5f, tz = cellZ(goal[i]) + 0.5f, dx = tx - m.x, dz = tz - m.z, far = hypotf(dx, dz);
        if (far > 1.6f) { goal[i] = -1; continue; } // got pushed away: look again
        if (far > 0.08f) {
            const float go = 0.9f * dt < far ? 0.9f * dt : far;
            m.x += dx / far * go, m.z += dz / far * go;
            m.yaw = atan2f(dx, dz);
            step[i] = fmodf(step[i] + dt * 6, 6.2832f);
            m.stride = step[i];
            busy[i] = 0;
            continue;
        }
        if (found != from) { goal[i] = next; continue; } // on to the next block
        goal[i] = from;
        if (leaving || selling[i]) continue;
        const int x = cellX(from), z = cellZ(from);
        busy[i] += dt;
        m.peek = 0.3f, m.lookTilt = 0.65f; // head down at the work
        if (farmer) {
            if (busy[i] > 1.5f && isCrop(get(x, g + 1, z))) { // pick it and plant again
                off[x][g + 1][z] = 0;
                dirty = true;
                busy[i] = 0;
                if (hypotf(p[0] - x, p[2] - z) < 8) playSfx(SFX_PLACE);
            }
        } else {
            m.yaw = isWet(get(x + 1, g, z)) ? 1.5708f : isWet(get(x - 1, g, z)) ? -1.5708f : isWet(get(x, g, z + 1)) ? 0 : 3.1416f;
            if (busy[i] > 12) {
                busy[i] = 0;
                if (fishBasket < 12) fishBasket++;
            }
        }
    }
}
// a villager says something and you tap an answer. -1 = closed
static int askChoice(const char *who, const char *line1, const char *line2, const char *const *choice, int count, C3D_RenderTarget *top, C3D_RenderTarget *bottom) {
    C2D_TextBuf tb = C2D_TextBufNew(512);
    auto text = [&](const char *s, float x, float y) {
        C2D_Text tx;
        C2D_TextBufClear(tb);
        C2D_TextParse(&tx, tb, s);
        C2D_DrawText(&tx, C2D_WithColor, x, y, 0, 0.5f, 0.5f, C2D_Color32(255, 255, 255, 255));
    };
    playSfx(SFX_VILLAGER);
    int picked = -1;
    while (picked < 0 && aptMainLoop()) {
        hidScanInput();
        const u32 down = hidKeysDown();
        if (down & (KEY_B | KEY_START | KEY_SELECT)) break;
        if (down & KEY_TOUCH) {
            touchPosition tp;
            hidTouchRead(&tp);
            if (tp.py < 28 && tp.px >= 260) break;
            const int i = (tp.py - 36) / 38;
            if (tp.py >= 36 && i < count) picked = i;
        }
        C3D_FrameBegin(C3D_FRAME_SYNCDRAW);
        C2D_TargetClear(top, C2D_Color32(120, 80, 40, 255));
        C2D_SceneBegin(top);
        text(who, 30, 60);
        text(line1, 30, 100);
        text(line2, 30, 122);
        C2D_TargetClear(bottom, C2D_Color32(50, 50, 55, 255));
        C2D_SceneBegin(bottom);
        C2D_DrawRectSolid(260, 4, 0, 56, 22, C2D_Color32(150, 90, 100, 255));
        text("CLOSE", 266, 8);
        text(who, 8, 8);
        for (int i = 0; i < count; i++) {
            C2D_DrawRectSolid(10, 36 + i * 38, 0, 300, 34, C2D_Color32(70, 110, 160, 255));
            text(choice[i], 22, 45 + i * 38);
        }
        C3D_FrameEnd(0);
    }
    C2D_TextBufDelete(tb);
    return picked;
}
static void talkBuilder(const float *p, float yaw, char *msg, size_t len, C3D_RenderTarget *top, C3D_RenderTarget *bottom) {
    if (buildState >= 2) { snprintf(msg, len, "Builder: still working on it!"); return; }
    if (buildState == 0) {
        const char *pick[4] = {houses[0].name, houses[1].name, houses[2].name, houses[3].name};
        const int c = askChoice("Builder", "Hi! Want me to build you a house?", "Pick the one you like.", pick, 4, top, bottom);
        if (c < 0) return;
        housePick = c;
        const char *ok[2] = {"Follow me!", "Never mind"};
        if (askChoice("Builder", "Great choice! Where do you want it?", "Take me to the spot.", ok, 2, top, bottom) != 0) return;
        buildState = 1;
        snprintf(msg, len, "Builders are following you");
        return;
    }
    const char *say[3] = {"Here", "A bit farther", "Cancel the house"};
    const int c = askChoice("Builder", "Is this the place?", "Face where the house should go.", say, 3, top, bottom);
    if (c == 2) buildState = 0, snprintf(msg, len, "Builder: okay, maybe next time");
    if (c != 0) return;
    if (planHouse(p, yaw)) buildState = 2, snprintf(msg, len, "Builder: on it!");
    else snprintf(msg, len, "Builder: no room! Pick flat, empty ground");
}
// one offer: give "cost" of one thing, get "gain" of another. A null pointer means diamonds
struct Trade { const char *give; int *from; int cost; const char *get; int *to; int gain; int *stock = nullptr; }; // stock: how many the seller has
static void openTrade(const char *who, const Trade *t, int count, C3D_RenderTarget *top, C3D_RenderTarget *bottom) {
    C2D_TextBuf tb = C2D_TextBufNew(512);
    auto text = [&](const char *s, float x, float y) {
        C2D_Text tx;
        C2D_TextBufClear(tb);
        C2D_TextParse(&tx, tb, s);
        C2D_DrawText(&tx, C2D_WithColor, x, y, 0, 0.45f, 0.45f, C2D_Color32(255, 255, 255, 255));
    };
    const char *note = "Tap an offer to trade";
    playSfx(SFX_VILLAGER);
    while (aptMainLoop()) {
        hidScanInput();
        u32 down = hidKeysDown();
        if (down & (KEY_B | KEY_START | KEY_SELECT)) break;
        if (down & KEY_TOUCH) {
            touchPosition tp;
            hidTouchRead(&tp);
            if (tp.py < 28 && tp.px >= 260) break;
            int i = (tp.py - 32) / 34;
            if (tp.py >= 32 && i < count) {
                int *from = t[i].from ? t[i].from : &mineral[EMERALD], *to = t[i].to ? t[i].to : &mineral[EMERALD];
                if (*to && !strcmp(t[i].get, "flint and steel")) note = "You already have one";
                else if (t[i].stock && *t[i].stock < t[i].gain) note = "Not enough fish yet, come back later";
                else if (*from >= t[i].cost) {
                    if (t[i].stock) *t[i].stock -= t[i].gain;
                    *from -= t[i].cost;
                    *to += t[i].gain;
                    saveGems();
                    note = "Thank you!";
                    playSfx(SFX_COIN);
                } else note = "You don't have enough yet";
            }
        }
        char s[64];
        C3D_FrameBegin(C3D_FRAME_SYNCDRAW);
        C2D_TargetClear(top, C2D_Color32(70, 96, 52, 255));
        C2D_SceneBegin(top);
        text(who, 165, 70);
        text(note, 120, 110);
        snprintf(s, sizeof(s), "Your emeralds: %d", mineral[EMERALD]);
        text(s, 140, 150);
        C2D_TargetClear(bottom, C2D_Color32(50, 50, 55, 255));
        C2D_SceneBegin(bottom);
        C2D_DrawRectSolid(260, 4, 0, 56, 22, C2D_Color32(150, 90, 100, 255));
        text("CLOSE", 268, 8);
        text(who, 8, 8);
        for (int i = 0; i < count; i++) {
            const int *from = t[i].from ? t[i].from : &mineral[EMERALD];
            C2D_DrawRectSolid(6, 32 + i * 34, 0, 308, 30, *from >= t[i].cost ? C2D_Color32(70, 130, 60, 255) : C2D_Color32(95, 95, 100, 255));
            snprintf(s, sizeof(s), "%d %s  >  %d %s   (have %d)", t[i].cost, t[i].give, t[i].gain, t[i].get, *from);
            text(s, 14, 40 + i * 34);
        }
        C3D_FrameEnd(0);
    }
    C2D_TextBufDelete(tb);
}
}
