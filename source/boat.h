#pragma once
// A rowboat with two paw flags. Include after world.h has defined Vtx, get() and blocked().
namespace bw {

const int BOATV = 1200;
struct Boat { bool there, riding; float x, y, z, yaw, row; }; // y is the water surface

static bool boatWater(float x, float surface, float z) {
    int t = get((int)floorf(x), (int)floorf(surface - 0.5f), (int)floorf(z));
    int up = get((int)floorf(x), (int)floorf(surface + 0.4f), (int)floorf(z));
    return (t == WATER || t == SEAGRASS) && up == AIR;
}
// puts the boat on the closest water you are facing
static bool boatPlace(Boat &b, const float *p, float yaw) {
    for (int far = 2; far <= 10; far++) {
        float x = floorf(p[0] + sinf(yaw) * far) + 0.5f, z = floorf(p[2] + cosf(yaw) * far) + 0.5f;
        for (int y = (int)floorf(p[1]) + 2; y >= (int)floorf(p[1]) - 6 && y > 0; y--)
            if (boatWater(x, y + 0.9f, z)) {
                b = {true, false, x, y + 0.9f, z, yaw, 0};
                return true;
            }
    }
    return false;
}
static bool boatNear(const Boat &b, const float *p) {
    return b.there && fabsf(p[0] - b.x) < 2.2f && fabsf(p[2] - b.z) < 2.2f && fabsf(p[1] - b.y) < 2.5f;
}
// circle pad: forward and back rows, left and right turns. returns how much it turned
static float boatRow(Boat &b, float fwd, float side, float dt) {
    float turn = side * 1.8f * dt; // pad right turns right
    b.yaw += turn;
    float step = fwd * 4.5f * dt;
    float nx = b.x + sinf(b.yaw) * step, nz = b.z + cosf(b.yaw) * step, nose = fwd < 0 ? -0.9f : 0.9f;
    if (boatWater(nx + sinf(b.yaw) * nose, b.y, nz + cosf(b.yaw) * nose)) b.x = nx, b.z = nz;
    if (fwd || side) b.row += dt * 6;
    return turn;
}
// gets off onto dry ground if there is some close by, or else into the water
static void boatLeave(Boat &b, float *p) {
    b.riding = false;
    for (int r = 1; r <= 3; r++)
        for (int k = 0; k < 8; k++) {
            float a = b.yaw + k * 0.7854f, x = b.x + sinf(a) * r, z = b.z + cosf(a) * r;
            for (int up = 0; up < 2; up++) {
                float y = floorf(b.y) + 1.01f + up;
                if (!blocked(x, y, z) && blocked(x, y - 0.1f, z)) {
                    p[0] = x, p[1] = y, p[2] = z;
                    return;
                }
            }
        }
    p[1] = b.y;
}
static int boatMesh(Vtx *v, const Boat &b) {
    int n = 0;
    const float tu = (23 % 4 * 16 + 8) / 64.0f, tv = 1 - (23 / 4 * 16 + 8) / 256.0f; // the white tile
    const float s = sinf(b.yaw), c = cosf(b.yaw);
    // x is right, y is up from the water, z is toward the front
    auto box = [&](float x0, float y0, float z0, float x1, float y1, float z1, int r, int g, int bl) {
        const float lo[3] = {x0, y0, z0}, hi[3] = {x1, y1, z1};
        const int uv[6][2] = {{0, 0}, {1, 0}, {1, 1}, {0, 0}, {1, 1}, {0, 1}};
        for (int f = 0; f < 6; f++) {
            int axis = f / 2, a1 = (axis + 1) % 3, a2 = (axis + 2) % 3;
            int shade = axis == 1 ? (f & 1 ? 255 : 140) : axis == 0 ? 205 : 175;
            for (int q = 0; q < 6; q++) {
                float pt[3];
                pt[axis] = (f & 1) ? hi[axis] : lo[axis];
                pt[a1] = uv[q][0] ? hi[a1] : lo[a1];
                pt[a2] = uv[q][1] ? hi[a2] : lo[a2];
                v[n++] = {b.x + pt[2] * s + pt[0] * c, b.y + pt[1], b.z + pt[2] * c - pt[0] * s, tu, tv,
                          (u8)(r * shade / 255), (u8)(g * shade / 255), (u8)(bl * shade / 255), 0};
            }
        }
    };
    box(-0.55f, 0.01f, -0.9f, 0.55f, 0.10f, 0.8f, 128, 90, 52);   // floor
    box(-0.68f, 0.01f, -0.9f, -0.55f, 0.36f, 0.8f, 166, 118, 68); // left side
    box(0.55f, 0.01f, -0.9f, 0.68f, 0.36f, 0.8f, 166, 118, 68);   // right side
    box(-0.55f, 0.01f, -1.05f, 0.55f, 0.36f, -0.9f, 150, 104, 60); // back
    box(-0.55f, 0.01f, 0.8f, 0.55f, 0.36f, 0.95f, 186, 134, 78);  // front, in two steps
    box(-0.32f, 0.01f, 0.95f, 0.32f, 0.36f, 1.12f, 204, 150, 88);
    box(-0.55f, 0.20f, -0.45f, 0.55f, 0.26f, -0.18f, 190, 140, 84); // seat
    const float swing = sinf(b.row) * 0.22f;
    for (int e = -1; e <= 1; e += 2) {
        auto part = [&](float out0, float out1, float y0, float z0, float y1, float z1, int r, int g, int bl) {
            box(e < 0 ? -out1 : out0, y0, z0, e < 0 ? -out0 : out1, y1, z1, r, g, bl);
        };
        part(0.55f, 0.95f, 0.36f, -0.04f, 0.43f, 0.04f, 120, 84, 48);                 // oar handle
        part(0.95f, 1.30f, 0.20f, swing - 0.04f, 0.27f, swing + 0.04f, 120, 84, 48);  // shaft
        part(1.30f, 1.55f, 0.04f, swing - 0.12f, 0.10f, swing + 0.12f, 176, 128, 74); // blade
        // a pole with a flag at each back corner, with a paw print on both faces
        float x = e * 0.6f;
        box(x - 0.03f, 0.36f, -1.0f, x + 0.03f, 1.45f, -0.94f, 110, 76, 44);
        box(x - 0.02f, 0.95f, -1.38f, x + 0.02f, 1.40f, -1.0f, 255, 168, 200);
        auto paw = [&](float y0, float z0, float y1, float z1) { box(x - 0.03f, y0, z0, x + 0.03f, y1, z1, 130, 50, 96); };
        paw(1.02f, -1.28f, 1.17f, -1.10f);
        for (int t = 0; t < 3; t++) paw(t == 1 ? 1.25f : 1.20f, -1.31f + t * 0.09f, t == 1 ? 1.33f : 1.28f, -1.25f + t * 0.09f);
    }
    return n;
}
}
