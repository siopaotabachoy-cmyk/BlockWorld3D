#pragma once
// Dogs: tame them, they follow, sit and fight. Include after mobs.h.
namespace bw {

const int DOGS = 3, DOGV = DOGS * 800;
struct Dog { bool there, tame, sit; float x, y, z, vy, yaw, step, cool; };
static Dog dogs[DOGS];
static int dogCollar[DOGS]; // 0 red, 1 yellow, 2 pink
static int dogFrom[DOGS + 1]; // where each dog's corners start, for its shadow

static bool dogBlocked(float x, float y, float z) {
    for (float dx = -0.2f; dx <= 0.2f; dx += 0.4f)
        for (float dz = -0.2f; dz <= 0.2f; dz += 0.4f)
            for (float dy = 0; dy < 0.9f; dy += 0.8f)
                if (isCube(get((int)floorf(x + dx), (int)floorf(y + dy), (int)floorf(z + dz)))) return true;
    return false;
}
static void saveDogs(unsigned seed) {
    char path[64];
    snprintf(path, sizeof(path), "sdmc:/3ds/BlockWorld3D/w%u.dogs", seed);
    if (FILE *f = fopen(path, "w")) {
        for (const Dog &d : dogs)
            if (d.there && d.tame) fprintf(f, "%f %f %f %d %d\n", d.x, d.y, d.z, (int)d.sit, dogCollar[&d - dogs]);
        fclose(f);
    }
}
// a new wild dog on dry ground near x, z
static bool addDog(float x, float z) {
    for (Dog &d : dogs) {
        if (d.there) continue;
        for (int k = 0; k < 24; k++) {
            float nx = x + (k % 5) - 2, nz = z + (k / 5) - 2;
            for (int y = H - 2; y > 0; y--) {
                int under = get((int)floorf(nx), y - 1, (int)floorf(nz));
                if (isWet(under)) break;
                if (isCube(under) && !dogBlocked(nx, y + 0.01f, nz)) {
                    d = {true, false, false, nx, y + 0.01f, nz, 0, 0, 0, 0};
                    return true;
                }
            }
        }
        return false;
    }
    return false;
}
// your dogs come back where you left them; two wild ones wait near the start
static void loadDogs(unsigned seed, float x, float z) {
    for (Dog &d : dogs) d = {};
    for (int &c : dogCollar) c = 0;
    char path[64];
    snprintf(path, sizeof(path), "sdmc:/3ds/BlockWorld3D/w%u.dogs", seed);
    int n = 0;
    if (FILE *f = fopen(path, "r")) {
        float dx, dy, dz;
        int sit;
        char line[96]; // older saves have no collar color, so read one line at a time
        while (n < DOGS && fgets(line, sizeof(line), f)) {
            int color = 0;
            if (sscanf(line, "%f %f %f %d %d", &dx, &dy, &dz, &sit, &color) < 4) break;
            dogCollar[n] = color >= 0 && color < 3 ? color : 0;
            dogs[n++] = {true, true, sit != 0, dx, dy, dz, 0, 0, 0, 0};
        }
        fclose(f);
    }
    if (n < 2) addDog(x + 5, z + 4);
    if (n < 1) addDog(x - 5, z + 6);
}
static int aimedDog(const float *eye, const float *aim, float reach) {
    for (float t = 0.3f; t < reach; t += 0.15f)
        for (int i = 0; i < DOGS; i++) {
            const Dog &d = dogs[i];
            float x = eye[0] + aim[0] * t - d.x, y = eye[1] + aim[1] * t - d.y, z = eye[2] + aim[2] * t - d.z;
            if (d.there && x * x + z * z < 0.3f && y > 0 && y < 1.1f) return i;
        }
    return -1;
}
// p is the player. home: the player is standing somewhere a dog can jump to
static void updateDogs(const float *p, bool home, float dt) {
    for (Dog &d : dogs) {
        if (!d.there) continue;
        float tx = p[0], tz = p[2], near = 2.2f;
        Mob *foe = nullptr;
        if (d.tame && !d.sit) {
            float best = 36;
            for (int i = 0; i < MAXMOB; i++) {
                Mob &m = mobs[i];
                float x = m.x - d.x, z = m.z - d.z, far = x * x + z * z;
                if (m.alive && m.type <= SKELETON && far < best && fabsf(m.y - d.y) < 2) best = far, foe = &m;
            }
            if (foe) tx = foe->x, tz = foe->z, near = 1.0f;
            float px = p[0] - d.x, pz = p[2] - d.z;
            if (home && px * px + pz * pz > 144) { d.x = p[0]; d.y = p[1]; d.z = p[2]; d.vy = 0; }
        }
        float x = tx - d.x, z = tz - d.z, far = sqrtf(x * x + z * z);
        bool walk = d.tame && !d.sit && far > near;
        if (far < 6 && far > 0.1f && !d.sit) d.yaw = atan2f(x, z); // looks at who it follows
        bool ground = dogBlocked(d.x, d.y - 0.1f, d.z);
        if (walk) {
            float speed = (far > 5 || foe ? 4.8f : 3.0f) * dt, nx = d.x + x / far * speed, nz = d.z + z / far * speed;
            d.yaw = atan2f(x, z);
            if (!dogBlocked(nx, d.y, nz)) d.x = nx, d.z = nz;
            else if (ground) d.vy = 7;
            d.step += dt * 11;
        } else d.step = 0;
        if (isWet(get((int)floorf(d.x), (int)floorf(d.y + 0.3f), (int)floorf(d.z)))) d.vy = 1.5f; // paddles
        else d.vy -= 20 * dt;
        float ny = d.y + d.vy * dt;
        if (ny > 1 && !dogBlocked(d.x, ny, d.z)) d.y = ny;
        else d.vy = 0;
        if (d.cool > 0) d.cool -= dt;
        if (foe && far <= 1.3f && d.cool <= 0) {
            d.cool = 1;
            foe->hp -= 3;
            foe->hurt = 0.25f;
            foe->vy = 4;
            if (foe->hp <= 0) foe->alive = false;
        }
    }
}
static int dogMesh(Vtx *v, float time) {
    int n = 0;
    const float tu = (23 % 4 * 16 + 8) / 64.0f, tv = 1 - (23 / 4 * 16 + 8) / 512.0f; // the white tile
    for (int i = 0; i < DOGS; i++) {
        dogFrom[i] = n;
        const Dog &d = dogs[i];
        if (!d.there) continue;
        const float s = sinf(d.yaw), c = cosf(d.yaw);
        // x is right, y is up from the ground, z is toward the nose
        auto box = [&](float x0, float y0, float z0, float x1, float y1, float z1, int r, int g, int b) {
            const float lo[3] = {x0, y0, z0}, hi[3] = {x1, y1, z1};
            const int uv[6][2] = {{0, 0}, {1, 0}, {1, 1}, {0, 0}, {1, 1}, {0, 1}};
            for (int f = 0; f < 6; f++) {
                int axis = f / 2, a1 = (axis + 1) % 3, a2 = (axis + 2) % 3;
                int shade = axis == 1 ? (f & 1 ? 255 : 150) : axis == 0 ? 210 : 185;
                for (int q = 0; q < 6; q++) {
                    float pt[3];
                    pt[axis] = (f & 1) ? hi[axis] : lo[axis];
                    pt[a1] = uv[q][0] ? hi[a1] : lo[a1];
                    pt[a2] = uv[q][1] ? hi[a2] : lo[a2];
                    v[n++] = {d.x + pt[2] * s + pt[0] * c, d.y + pt[1], d.z + pt[2] * c - pt[0] * s, tu, tv,
                              (u8)(r * shade / 255), (u8)(g * shade / 255), (u8)(b * shade / 255), 0};
                }
            }
        };
        auto fur = [&](float x0, float y0, float z0, float x1, float y1, float z1) { box(x0, y0, z0, x1, y1, z1, 218, 214, 208); };
        const float swing = sinf(d.step) * 0.09f, drop = d.sit ? 0.18f : 0;
        for (int e = -1; e <= 1; e += 2) {
            float x = e * 0.12f;
            fur(x - 0.06f, 0, 0.14f + e * swing, x + 0.06f, 0.34f, 0.26f + e * swing); // front legs
            if (d.sit) fur(x - 0.06f, 0, -0.30f, x + 0.06f, 0.12f, -0.02f);             // folded back legs
            else fur(x - 0.06f, 0, -0.36f - e * swing, x + 0.06f, 0.34f, -0.24f - e * swing);
            fur(x - 0.07f, 0.84f, 0.34f, x + 0.03f * e, 0.96f, 0.41f);                    // ears
            box(x * 0.75f - 0.03f, 0.70f, 0.555f, x * 0.75f + 0.03f, 0.76f, 0.57f, 40, 32, 30); // eyes
        }
        fur(-0.19f, 0.32f - drop, -0.38f, 0.19f, 0.60f - drop, 0.02f);          // hips
        fur(-0.23f, 0.29f, 0.02f, 0.23f, 0.69f, 0.32f);                          // chest
        fur(-0.19f, 0.52f, 0.30f, 0.19f, 0.84f, 0.55f);                          // head
        box(-0.09f, 0.52f, 0.55f, 0.09f, 0.66f, 0.72f, 190, 176, 164);           // snout
        box(-0.04f, 0.61f, 0.72f, 0.04f, 0.665f, 0.735f, 40, 32, 30);            // nose
        static const int collar[3][3] = {{200,40,40}, {240,200,40}, {236,110,170}};
        const int *cc = collar[dogCollar[&d - dogs]];
        if (d.tame) box(-0.20f, 0.50f, 0.27f, 0.20f, 0.72f, 0.33f, cc[0], cc[1], cc[2]); // collar
        float wag = d.tame ? sinf(time * 9) * 0.08f : 0;
        if (d.sit) fur(wag - 0.05f, 0.14f, -0.72f, wag + 0.05f, 0.24f, -0.36f);
        else if (d.tame) fur(wag - 0.05f, 0.52f, -0.50f, wag + 0.05f, 0.86f, -0.38f); // happy tail, up
        else fur(-0.05f, 0.44f, -0.70f, 0.05f, 0.54f, -0.36f);
    }
    dogFrom[DOGS] = n;
    return n;
}
}
