#pragma once
// Rails, a minecart and the bed you wake up at. Include after stations.h.
// A rail is a RUG with a mark in "off" (1 rail, 2 powered, 3 activator), so old world saves stay as they are.
namespace bw {

const int CARTV = 6 * 36;
struct Cart { bool owned, riding; int x, y, z, dx, dz; float t, speed; }; // t: 0..1 from this rail to the next
static Cart cart;
static int railStock[3], railMode, railPick, railHand; // railMode: kind being laid, 0 = none
static int bedAt[3];
static float bedStand[3];
static bool hasBed;

static int railAt(int x, int y, int z) {
    if (x < 0 || y < 0 || z < 0 || x >= W || y >= H || z >= D || map[x][y][z] != RUG) return 0;
    return off[x][y][z] >= 1 && off[x][y][z] <= 3 ? off[x][y][z] : 0;
}
// is there a rail next door, level, one up or one down?
static bool railNext(int x, int y, int z, int dx, int dz, int &ny) {
    for (int up : {0, 1, -1})
        if (railAt(x + dx, y + up, z + dz)) { ny = y + up; return true; }
    return false;
}
static void saveRails(unsigned seed) {
    char path[64];
    snprintf(path, sizeof(path), "sdmc:/3ds/BlockWorld3D/w%u.rails", seed);
    if (FILE *f = fopen(path, "w")) {
        fprintf(f, "%d %d %d\n", railStock[0], railStock[1], railStock[2]);
        fprintf(f, "%d %d %d %d %d %d\n", (int)cart.owned, cart.x, cart.y, cart.z, cart.dx, cart.dz);
        fprintf(f, "%d %d %d %d %f %f %f\n", (int)hasBed, bedAt[0], bedAt[1], bedAt[2], bedStand[0], bedStand[1], bedStand[2]);
        fclose(f);
    }
}
static void loadRails(unsigned seed) {
    cart = {};
    railMode = 0;
    hasBed = false;
    for (int &n : railStock) n = 0;
    char path[64];
    snprintf(path, sizeof(path), "sdmc:/3ds/BlockWorld3D/w%u.rails", seed);
    if (FILE *f = fopen(path, "r")) {
        int owned = 0, bed = 0;
        if (fscanf(f, "%d %d %d", &railStock[0], &railStock[1], &railStock[2]) == 3 &&
            fscanf(f, "%d %d %d %d %d %d", &owned, &cart.x, &cart.y, &cart.z, &cart.dx, &cart.dz) == 6) cart.owned = owned;
        if (fscanf(f, "%d %d %d %d %f %f %f", &bed, &bedAt[0], &bedAt[1], &bedAt[2], &bedStand[0], &bedStand[1], &bedStand[2]) == 7) hasBed = bed;
        fclose(f);
    }
}
static void setBed(const int *cell, const float *p) {
    hasBed = true;
    for (int i = 0; i < 3; i++) bedAt[i] = cell[i], bedStand[i] = p[i];
}
// where you wake up: by your bed if it is still there, or else the world spawn
static bool wakeAtBed(float *p) {
    if (!hasBed || get(bedAt[0], bedAt[1], bedAt[2]) != BED || blocked(bedStand[0], bedStand[1], bedStand[2])) return false;
    for (int i = 0; i < 3; i++) p[i] = bedStand[i];
    return true;
}
static bool layRail(const int *c, float yaw) {
    const int x = c[0], y = c[1], z = c[2];
    if (!railMode || !railStock[railMode - 1] || x < 0 || z < 0 || x >= W || z >= D || y < 1 || y >= H) return false;
    if (map[x][y][z] != AIR || !isCube(get(x, y - 1, z))) return false;
    map[x][y][z] = RUG;
    off[x][y][z] = railMode;
    railStock[railMode - 1]--;
    return true;
}
// call just before a block is cleared: a rail there goes back in your pocket
static bool takeRail(int x, int y, int z, bool creative) {
    const int kind = railAt(x, y, z);
    if (!kind) return false;
    if (!creative) railStock[kind - 1]++;
    off[x][y][z] = 0;
    return true;
}
// puts the cart on the closest rail in front of you
static bool cartPlace(const float *p, float yaw) {
    for (int far = 1; far <= 6; far++) {
        const int x = (int)floorf(p[0] + sinf(yaw) * far), z = (int)floorf(p[2] + cosf(yaw) * far);
        for (int up : {0, 1, -1}) {
            const int y = (int)floorf(p[1] + 0.1f) + up;
            if (!railAt(x, y, z)) continue;
            int dx = fabsf(sinf(yaw)) > fabsf(cosf(yaw)) ? (sinf(yaw) > 0 ? 1 : -1) : 0;
            int dz = dx ? 0 : (cosf(yaw) > 0 ? 1 : -1), ny;
            if (!railNext(x, y, z, dx, dz, ny) && !railNext(x, y, z, -dx, -dz, ny)) { const int was = dx; dx = dz; dz = was; }
            cart = {true, false, x, y, z, dx, dz, 0, 0};
            return true;
        }
    }
    return false;
}
// how high the track is in the middle of a rail: half way up if it is a slope
static float railMiddle(int x, int y, int z) {
    int ny;
    for (int d = 0; d < 4; d++)
        if (railNext(x, y, z, d == 0 ? 1 : d == 1 ? -1 : 0, d == 2 ? 1 : d == 3 ? -1 : 0, ny) && ny > y) return y + 0.5f;
    return y;
}
static void cartPos(float *p) {
    int ny = cart.y;
    if (cart.t > 0) railNext(cart.x, cart.y, cart.z, cart.dx, cart.dz, ny);
    p[0] = cart.x + 0.5f + cart.dx * cart.t;
    const float from = railMiddle(cart.x, cart.y, cart.z);
    const float to = cart.t > 0 ? railMiddle(cart.x + cart.dx, ny, cart.z + cart.dz) : from;
    p[1] = from + (to - from) * cart.t + 0.07f;
    p[2] = cart.z + 0.5f + cart.dz * cart.t;
}
static bool cartNear(const float *p) {
    float c[3];
    cartPos(c);
    return cart.owned && fabsf(p[0] - c[0]) < 1.8f && fabsf(p[2] - c[2]) < 1.8f && fabsf(p[1] - c[1]) < 2;
}
static void cartTurnBack() {
    int ny;
    if (cart.t > 0 && railNext(cart.x, cart.y, cart.z, cart.dx, cart.dz, ny)) {
        cart.x += cart.dx, cart.z += cart.dz, cart.y = ny;
        cart.t = 1 - cart.t;
    } else cart.t = 0;
    cart.dx = -cart.dx, cart.dz = -cart.dz;
}
// pad forward pushes the way you look, back brakes. turn: how far your view swings with the cart
static bool cartRide(float fwd, float yaw, float dt, float &turn) {
    turn = 0;
    const float facing = sinf(yaw) * cart.dx + cosf(yaw) * cart.dz;
    if (fwd > 0 && facing < -0.3f && cart.speed < 0.5f) cartTurnBack();
    else if (fwd > 0) cart.speed += (facing < -0.3f ? -6 : 4) * fwd * dt;
    else if (fwd < 0) cart.speed += 8 * fwd * dt;
    const int under = railAt(cart.x, cart.y, cart.z);
    if (under == 2) cart.speed += 12 * dt;
    cart.speed -= 0.6f * dt;
    cart.speed = cart.speed < 0 ? 0 : cart.speed > 8 ? 8 : cart.speed;
    float move = cart.speed * dt;
    for (int i = 0; i < 4 && move > 0; i++) {
        int ny;
        if (cart.t == 0 && !railNext(cart.x, cart.y, cart.z, cart.dx, cart.dz, ny)) { // corner or end
            const int ox = cart.dx, oz = cart.dz;
            if (railNext(cart.x, cart.y, cart.z, oz, -ox, ny)) cart.dx = oz, cart.dz = -ox;
            else if (railNext(cart.x, cart.y, cart.z, -oz, ox, ny)) cart.dx = -oz, cart.dz = ox;
            else { cart.speed = 0; break; }
            turn += atan2f((float)cart.dx, (float)cart.dz) - atan2f((float)ox, (float)oz);
        }
        if (!railNext(cart.x, cart.y, cart.z, cart.dx, cart.dz, ny)) { cart.t = 0; cart.speed = 0; break; }
        const float step = move < 1 - cart.t ? move : 1 - cart.t;
        cart.t += step;
        move -= step;
        if (cart.t >= 0.999f) {
            cart.x += cart.dx, cart.z += cart.dz, cart.y = ny, cart.t = 0;
            if (railAt(cart.x, cart.y, cart.z) == 3) { cart.speed = 0; return false; } // activator: everybody out
        }
    }
    return true;
}
static void railBox(Vtx *v, int &n, int max, float ox, float oy, float oz, float s, float c, float rise,
                    const float *lo, const float *hi, int r, int g, int b, u8 lit) {
    const float tu = (23 % 4 * 16 + 8) / 64.0f, tv = 1 - (23 / 4 * 16 + 8) / 512.0f; // the white tile
    const int uv[6][2] = {{0, 0}, {1, 0}, {1, 1}, {0, 0}, {1, 1}, {0, 1}};
    for (int f = 0; f < 6; f++) {
        const int axis = f / 2, a1 = (axis + 1) % 3, a2 = (axis + 2) % 3;
        const int shade = axis == 1 ? (f & 1 ? 255 : 140) : axis == 0 ? 205 : 175;
        if (n + 6 > max) return;
        for (int q = 0; q < 6; q++) {
            float pt[3];
            pt[axis] = (f & 1) ? hi[axis] : lo[axis];
            pt[a1] = uv[q][0] ? hi[a1] : lo[a1];
            pt[a2] = uv[q][1] ? hi[a2] : lo[a2];
            // x is right, z is forward, measured from the middle of the block
            v[n++] = {ox + pt[2] * s + pt[0] * c, oy + pt[1] + rise * (pt[2] + 0.5f), oz + pt[2] * c - pt[0] * s, tu, tv,
                      (u8)(r * shade / 255), (u8)(g * shade / 255), (u8)(b * shade / 255), lit};
        }
    }
}
static void railMesh(Vtx *v, int &n, int max, int x, int y, int z, u8 lit) {
    const int kind = railAt(x, y, z), dirs[4][2] = {{0, 1}, {1, 0}, {0, -1}, {-1, 0}};
    bool to[4];
    int high[4], ny = y;
    for (int i = 0; i < 4; i++) {
        to[i] = railNext(x, y, z, dirs[i][0], dirs[i][1], ny);
        high[i] = to[i] && ny > y;
    }
    auto box = [&](int d, float x0, float y0, float z0, float x1, float y1, float z1, float rise, int r, int g, int b) {
        const float lo[3] = {x0, y0, z0}, hi[3] = {x1, y1, z1};
        railBox(v, n, max, x + 0.5f, y, z + 0.5f, (float)dirs[d][0], (float)dirs[d][1], rise, lo, hi, r, g, b, lit);
    };
    const int mr = kind == 2 ? 235 : 190, mg = kind == 2 ? 196 : 190, mb = kind == 2 ? 60 : 196;
    auto track = [&](int d, float z0, float z1, float rise) {
        for (float at = z0 + 0.06f; at < z1; at += 0.25f) box(d, -0.42f, 0.01f, at, 0.42f, 0.05f, at + 0.12f, rise, 130, 94, 56);
        for (int e = -1; e <= 1; e += 2) box(d, e * 0.3f - 0.04f, 0.05f, z0, e * 0.3f + 0.04f, 0.10f, z1, rise, mr, mg, mb);
        if (kind > 1) box(d, -0.05f, 0.02f, z0, 0.05f, 0.07f, z1, rise, kind == 2 ? 200 : 120, 30, 26);
    };
    const bool alongX = to[1] || to[3], alongZ = to[0] || to[2];
    if (alongX && alongZ && !(to[0] && to[2]) && !(to[1] && to[3])) { // a corner: two half tracks
        for (int d = 0; d < 4; d++)
            if (to[d]) track(d, 0, 0.5f, 0);
        return;
    }
    const int d = alongX && !(to[0] && to[2]) ? 1 : 0;
    // a slope climbs from the low end to the high end
    if (high[d]) track(d, -0.5f, 0.5f, 1);
    else if (high[d + 2]) track(d + 2, -0.5f, 0.5f, 1);
    else track(d, -0.5f, 0.5f, 0);
}
static int cartMesh(Vtx *v) {
    int n = 0;
    float p[3];
    cartPos(p);
    auto box = [&](float x0, float y0, float z0, float x1, float y1, float z1, int g) {
        const float lo[3] = {x0, y0, z0}, hi[3] = {x1, y1, z1};
        railBox(v, n, CARTV, p[0], p[1], p[2], (float)cart.dx, (float)cart.dz, 0, lo, hi, g, g, g + 6, 0);
    };
    box(-0.40f, 0.08f, -0.48f, 0.40f, 0.18f, 0.48f, 96);   // floor
    box(-0.48f, 0.08f, -0.48f, -0.40f, 0.60f, 0.48f, 156); // sides
    box(0.40f, 0.08f, -0.48f, 0.48f, 0.60f, 0.48f, 156);
    box(-0.40f, 0.08f, -0.56f, 0.40f, 0.60f, -0.48f, 140); // ends
    box(-0.40f, 0.08f, 0.48f, 0.40f, 0.60f, 0.56f, 140);
    return n;
}
}
