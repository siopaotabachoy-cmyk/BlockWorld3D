#pragma once
// Harvest drops: crops pop out, bounce, then fly to you. Include before sweetcat.h
namespace bw {
struct Drop { float x, y, z, vx, vy, vz, age; int *into; int kind; }; // into = null: empty slot
const int MAXDROP = 48;
static Drop drops[MAXDROP];
enum { D_SEEDS, D_WHEAT, D_CARROT, D_POTATO, D_TOMATO, D_CABBAGE, D_SWEET };
const int D_BLOCK = 100; // D_BLOCK + block type = a mined block

// gives you everything still on the ground (before saving or changing worlds)
static void collectDrops() {
    for (Drop &d : drops)
        if (d.into) { (*d.into)++; d.into = nullptr; }
}
// pops "count" items out of the block at (x, y, z). each one adds 1 to "into" when picked up
static void dropItems(int x, int y, int z, int *into, int kind, int count) {
    for (Drop &d : drops) {
        if (count <= 0) return;
        if (d.into) continue;
        d = {x + 0.5f, y + 0.4f, z + 0.5f, (rand() % 200 - 100) / 80.0f, 3 + (rand() % 100) / 60.0f,
             (rand() % 200 - 100) / 80.0f, 0, into, kind};
        count--;
    }
    *into += count; // no free slot: give the rest right away
}
// p is your feet
static void updateDrops(float dt, const float *p) {
    bool got = false;
    for (Drop &d : drops) {
        if (!d.into) continue;
        d.age += dt;
        const float dx = p[0] - d.x, dy = p[1] + 0.8f - d.y, dz = p[2] - d.z;
        const float far = sqrtf(dx * dx + dy * dy + dz * dz);
        Mob *helper = nullptr;
        for (Mob &m : mobs)
            if (m.alive && m.type == ALLAY && fabsf(m.x - d.x) < (m.carry > 0 ? 1.5f : 8) && fabsf(m.z - d.z) < (m.carry > 0 ? 1.5f : 8)) { helper = &m; break; }
        if (helper && d.age > 0.4f && d.age < 9) {
            const float ax = helper->x - d.x, ay = helper->y + 0.2f - d.y, az = helper->z - d.z;
            const float away = sqrtf(ax * ax + ay * ay + az * az);
            if (away > 0.6f) { // the item floats to the allay
                const float step = 6 * dt > away ? away : 6 * dt;
                d.x += ax / away * step; d.y += ay / away * step; d.z += az / away * step;
                continue;
            }
            d.x = helper->x, d.y = helper->y + 0.1f, d.z = helper->z;
            helper->carry = 0.3f; // then the allay brings it over
            if (d.age > 1.5f && fabsf(helper->x - p[0]) < 1.8f && fabsf(helper->z - p[2]) < 1.8f) {
                (*d.into)++;
                d.into = nullptr;
                got = true;
            }
            continue;
        }
        const bool pull = d.age > 0.8f && far < 8;
        if ((d.age > 0.8f && far < 0.7f) || d.age > 10) { // picked up (never lost)
            (*d.into)++;
            d.into = nullptr;
            got = true;
            continue;
        }
        if (pull) {
            float step = (4 + d.age * 3) * dt;
            if (step > far) step = far;
            d.x += dx / far * step; d.y += dy / far * step; d.z += dz / far * step;
            continue;
        }
        d.vy -= 14 * dt;
        float nx = d.x + d.vx * dt, ny = d.y + d.vy * dt, nz = d.z + d.vz * dt;
        if (isCube(get((int)floorf(nx), (int)floorf(d.y), (int)floorf(nz)))) { nx = d.x; nz = d.z; }
        if (isCube(get((int)floorf(nx), (int)floorf(ny - 0.15f), (int)floorf(nz)))) { ny = d.y; d.vx = d.vy = d.vz = 0; }
        d.x = nx; d.y = ny; d.z = nz;
    }
    if (got) playSfx(SFX_COIN);
}
// little pictures on the top screen, hidden behind blocks
static void drawDrops(const DreamCam &cam, const float *eye, const int rgb[][3]) {
    for (const Drop &o : drops) {
        if (!o.into) continue;
        float d[3] = {o.x - eye[0], o.y + 0.1f - eye[1], o.z - eye[2]}, px, py;
        const float len = sqrtf(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]);
        if (len < 0.4f) continue;
        for (float &k : d) k /= len;
        if (!dreamProject(cam, d[0], d[1], d[2], px, py)) continue;
        const Hit wall = trace(eye, d, len);
        if (wall.block && isCube(wall.block) && wall.dist < len) continue;
        float r = 30 / len;
        r = r < 3 ? 3 : r > 11 ? 11 : r;
        const u32 line = C2D_Color32(40, 28, 12, 255), leaf = C2D_Color32(70, 160, 50, 255);
        auto ball = [&](float ox, float oy, float size, u32 c) {
            C2D_DrawCircleSolid(px + ox * r, py + oy * r, 0, size * r + 1, line);
            C2D_DrawCircleSolid(px + ox * r, py + oy * r, 0, size * r, c);
        };
        if (o.kind >= D_BLOCK) { // a small spinning block
            const int *c = rgb[o.kind - D_BLOCK];
            const float w = r * (0.5f + 0.4f * fabsf(cosf(o.age * 4)));
            C2D_DrawRectSolid(px - w - 1, py - r * 0.8f - 1, 0, w * 2 + 2, r * 1.6f + 2, line);
            C2D_DrawRectSolid(px - w, py - r * 0.8f, 0, w * 2, r * 1.6f, C2D_Color32(c[0], c[1], c[2], 255));
            C2D_DrawRectSolid(px - w, py - r * 0.8f, 0, w * 2, r * 0.4f, C2D_Color32(255, 255, 255, 70));
        } else if (o.kind == D_SEEDS) {
            const u32 c = C2D_Color32(150, 190, 70, 255);
            ball(-0.5f, 0.2f, 0.35f, c); ball(0.4f, 0.4f, 0.35f, c); ball(0.1f, -0.4f, 0.35f, c);
        } else if (o.kind == D_WHEAT) {
            const u32 c = C2D_Color32(232, 196, 70, 255);
            ball(0, -0.6f, 0.4f, c); ball(0, 0, 0.45f, c); ball(0, 0.6f, 0.3f, c);
        } else if (o.kind == D_CARROT) {
            const u32 c = C2D_Color32(245, 130, 30, 255);
            C2D_DrawTriangle(px - r * 0.6f, py - r * 0.4f, c, px + r * 0.6f, py - r * 0.4f, c, px, py + r, c, 0);
            ball(0, -0.6f, 0.35f, leaf);
        } else if (o.kind == D_TOMATO) {
            ball(0, 0.1f, 0.8f, C2D_Color32(220, 45, 35, 255)); ball(0, -0.7f, 0.25f, leaf);
        } else if (o.kind == D_CABBAGE) {
            ball(0, 0, 0.85f, C2D_Color32(120, 190, 80, 255)); ball(0, -0.1f, 0.45f, C2D_Color32(185, 230, 140, 255));
        } else {
            const u32 c = o.kind == D_SWEET ? C2D_Color32(150, 70, 120, 255) : C2D_Color32(200, 160, 95, 255);
            ball(-0.3f, 0.1f, 0.6f, c); ball(0.35f, -0.1f, 0.55f, c);
        }
    }
}
}
