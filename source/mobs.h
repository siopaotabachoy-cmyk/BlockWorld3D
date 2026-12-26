#pragma once
// Mobs: slimes hop around all the time, zombies come out at night. Only in Survival, never on Peaceful
// Include after world.h has defined Vtx, blocked(), trace() and playSfx()

namespace bw {
struct Mob { bool alive, zombie; float x, y, z, vy, yaw, cool, hurt; int hp; };
const int MAXMOB = 8;
const int MOBV = MAXMOB * 8 * 36; // up to 8 boxes per mob
static Mob mobs[MAXMOB];
static float spawnWait = 5;

static void clearMobs() {
    memset(mobs, 0, sizeof(mobs));
    spawnWait = 8;
}
static void spawnMob(bool zombie, const float *p) {
    for (int i = 0; i < MAXMOB; i++) {
        if (mobs[i].alive) continue;
        float a = (rand() % 628) / 100.0f, far = 9 + rand() % 7;
        float x = p[0] + sinf(a) * far, z = p[2] + cosf(a) * far;
        if (x < 1 || z < 1 || x >= W - 1 || z >= D - 1) return;
        int y = H - 1;
        while (y > 0 && !get((int)x, y, (int)z)) y--;
        int under = get((int)x, y, (int)z);
        if (under != GRASS && under != DIRT && under != SAND && under != STONE) return; // not in water or on roofs
        if (blocked(x, y + 1.01f, z)) return;
        mobs[i] = {true, zombie, x, y + 1.01f, z, 0, 0, 1, 0, zombie ? 8 : 4};
        return;
    }
}
// moves every mob and returns how much damage the player takes. diff: 1 easy, 2 normal, 3 hard
static int updateMobs(float dt, const float *p, int diff, bool night) {
    int slimes = 0, zombies = 0, damage = 0;
    for (int i = 0; i < MAXMOB; i++)
        if (mobs[i].alive) (mobs[i].zombie ? zombies : slimes)++;
    if ((spawnWait -= dt) <= 0) {
        spawnWait = 6 - diff;
        if (night && zombies < diff + 2) spawnMob(true, p);
        else if (slimes < 2) spawnMob(false, p);
    }
    for (int i = 0; i < MAXMOB; i++) {
        Mob &m = mobs[i];
        if (!m.alive) continue;
        if (m.zombie && !night) { m.alive = false; continue; } // gone by morning
        if (m.cool > 0) m.cool -= dt;
        if (m.hurt > 0) m.hurt -= dt;
        float dx = p[0] - m.x, dz = p[2] - m.z, dist = sqrtf(dx * dx + dz * dz);
        if (dist > 26) { m.alive = false; continue; }
        if (dist < 12) m.yaw = atan2f(dx, dz);
        else if (rand() % 120 == 0) m.yaw = (rand() % 628) / 100.0f; // wander
        bool ground = blocked(m.x, m.y - 0.1f, m.z);
        float speed = dist < 0.8f ? 0 : m.zombie ? 1.3f + diff * 0.2f : ground ? 0 : 1.8f; // slimes only move mid-hop
        if (!m.zombie && ground && m.vy <= 0 && rand() % 40 == 0) m.vy = 6;
        float nx = m.x + sinf(m.yaw) * speed * dt, nz = m.z + cosf(m.yaw) * speed * dt;
        bool bumped = false;
        if (!blocked(nx, m.y, m.z)) m.x = nx; else bumped = true;
        if (!blocked(m.x, m.y, nz)) m.z = nz; else bumped = true;
        if (bumped && ground) m.vy = 7; // hop up one block
        m.vy -= 20 * dt;
        float ny = m.y + m.vy * dt;
        if (ny < H - 2 && !blocked(m.x, ny, m.z)) m.y = ny;
        else m.vy = 0;
        if (dist < 1.1f && fabsf(p[1] - m.y) < 1.4f && m.cool <= 0) {
            damage += m.zombie ? diff + 1 : diff == 3 ? 2 : 1;
            m.cool = 1.3f;
        }
    }
    return damage;
}
// the mob in the crosshair, or -1
static int aimedMob(const float *eye, const float *aim, float reach) {
    int best = -1;
    for (int i = 0; i < MAXMOB; i++) {
        if (!mobs[i].alive) continue;
        float c[3] = {mobs[i].x - eye[0], mobs[i].y - eye[1], mobs[i].z - eye[2]};
        for (float t = 0.3f; t < reach; t += 0.15f) {
            float x = aim[0] * t - c[0], y = aim[1] * t - c[1], z = aim[2] * t - c[2];
            if (x * x + z * z < 0.25f && y > 0 && y < (mobs[i].zombie ? 1.8f : 0.8f)) { best = i; reach = t; }
        }
    }
    return best;
}
// builds the little box models, returns the number of vertices
static int mobMesh(Vtx *v) {
    int n = 0;
    for (int i = 0; i < MAXMOB; i++) {
        const Mob &m = mobs[i];
        if (!m.alive) continue;
        float s = sinf(m.yaw), c = cosf(m.yaw);
        auto box = [&](float x0, float y0, float z0, float x1, float y1, float z1, int tile) {
            const float lo[3] = {x0, y0, z0}, hi[3] = {x1, y1, z1};
            const int uv[6][2] = {{0, 0}, {1, 0}, {1, 1}, {0, 0}, {1, 1}, {0, 1}};
            for (int f = 0; f < 6; f++) {
                int axis = f / 2, a1 = (axis + 1) % 3, a2 = (axis + 2) % 3;
                u8 light = axis == 1 ? (f & 1 ? 255 : 140) : axis == 0 ? 205 : 175;
                u8 other = m.hurt > 0 ? light / 3 : light; // flashes red when hit
                for (int q = 0; q < 6; q++) {
                    float pt[3];
                    pt[axis] = (f & 1) ? hi[axis] : lo[axis];
                    pt[a1] = uv[q][0] ? hi[a1] : lo[a1];
                    pt[a2] = uv[q][1] ? hi[a2] : lo[a2];
                    v[n++] = {m.x + pt[0] * c + pt[2] * s, m.y + pt[1], m.z - pt[0] * s + pt[2] * c,
                              (tile % 4 * 16 + 0.01f + uv[q][0] * 15.98f) / 64,
                              1 - (tile / 4 * 16 + 0.01f + uv[q][1] * 15.98f) / 256, light, other, other, 0};
                }
            }
        };
        if (m.zombie) {
            box(-0.22f, 0, -0.12f, -0.02f, 0.7f, 0.12f, 21);     // legs
            box(0.02f, 0, -0.12f, 0.22f, 0.7f, 0.12f, 21);
            box(-0.26f, 0.7f, -0.14f, 0.26f, 1.35f, 0.14f, 22);  // shirt
            box(-0.42f, 1.12f, -0.1f, -0.26f, 1.3f, 0.6f, 0);    // arms reaching out
            box(0.26f, 1.12f, -0.1f, 0.42f, 1.3f, 0.6f, 0);
            box(-0.24f, 1.35f, -0.24f, 0.24f, 1.82f, 0.24f, 0);  // head
            box(-0.15f, 1.6f, 0.24f, -0.06f, 1.68f, 0.26f, 20);  // eyes
            box(0.06f, 1.6f, 0.24f, 0.15f, 1.68f, 0.26f, 20);
        } else {
            box(-0.4f, 0, -0.4f, 0.4f, 0.7f, 0.4f, 0);
            box(-0.24f, 0.36f, 0.4f, -0.1f, 0.5f, 0.42f, 20);    // eyes and mouth
            box(0.1f, 0.36f, 0.4f, 0.24f, 0.5f, 0.42f, 20);
            box(-0.08f, 0.18f, 0.4f, 0.08f, 0.24f, 0.42f, 20);
        }
    }
    return n;
}
}
