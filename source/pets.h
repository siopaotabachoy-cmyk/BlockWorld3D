#pragma once
// Mobs from add-ons: they walk around and are friendly. Include after mobs.h
#include "mobpack.h"

namespace bw {
struct Pet { int count; Vtx *shape, *draw; C3D_Tex tex; float x, y, z, vy, yaw, wait; char name[32]; float pat, tall, wide; bool still, hidden; int model; bool bad, chase; int hp; float cool; };
const int CRITTERS = 6;
const int FURN = 32, FIRST_COPY = PET_TYPES + CRITTERS; // placed furniture
static Pet pets[FIRST_COPY + FURN]; // add-on mobs first, then the built-in critters

// Original critters: each box is x0 y0 z0 x1 y1 z1 (in blocks) and a color. +z is the front
#define CRITTER_FILE "sdmc:/3ds/BlockWorld3D/critters.cfg"
static const char *critterNames[CRITTERS] = {"Puddle", "Sprig", "Nutmeg", "Mochi", "Biscuit", "Pip"};
static const u8 critterPal[16][3] = {{80,170,235}, {190,230,255}, {110,190,80}, {50,125,50},
                                    {215,130,55}, {105,65,40}, {25,25,35}, {255,255,255},
                                    {255,215,80}, {245,140,40}, {245,145,180}, {70,150,230}, {55,65,105},
                                    {240,150,155}, {232,196,170}, {90,70,64}}; // cheeks, peach, brown
struct Part { float b[6]; int c; };
static const Part critterParts[CRITTERS][32] = {
    {   // Puddle: a blue slime pup with a drop on top
        {{-.3f, .09f, -.3f, .3f, .5f, .26f}, 0},
        {{-.24f, .5f, -.24f, .24f, .58f, .2f}, 0},
        {{-.07f, .58f, -.07f, .07f, .68f, .07f}, 0},
        {{-.035f, .68f, -.035f, .035f, .76f, .035f}, 1},
        {{-.2f, .12f, .26f, .2f, .24f, .27f}, 1},
        {{-.19f, .42f, .26f, -.11f, .48f, .27f}, 1},
        {{-.18f, .28f, .26f, -.09f, .37f, .272f}, 6},
        {{-.168f, .332f, .272f, -.138f, .362f, .278f}, 7},
        {{.09f, .28f, .26f, .18f, .37f, .272f}, 6},
        {{.102f, .332f, .272f, .132f, .362f, .278f}, 7},
        {{.2f, .23f, .26f, .27f, .275f, .27f}, 13},
        {{-.27f, .23f, .26f, -.2f, .275f, .27f}, 13},
        {{.07f, 0, -.2f, .22f, .09f, -.05f}, 11},
        {{-.22f, 0, -.2f, -.07f, .09f, -.05f}, 11},
        {{.07f, 0, .06f, .22f, .09f, .21f}, 11},
        {{-.22f, 0, .06f, -.07f, .09f, .21f}, 11}},
    {   // Sprig: a little frog with a leaf
        {{-.27f, .1f, -.3f, .27f, .4f, .16f}, 2},
        {{-.18f, .1f, .16f, .18f, .22f, .18f}, 14},
        {{-.25f, .34f, .08f, .25f, .62f, .4f}, 2},
        {{-.02f, .62f, .14f, .02f, .74f, .18f}, 3},
        {{-.02f, .7f, .16f, .16f, .76f, .28f}, 3},
        {{-.16f, .42f, .4f, .16f, .45f, .41f}, 3},
        {{.07f, .62f, .18f, .23f, .72f, .36f}, 2},
        {{-.23f, .62f, .18f, -.07f, .72f, .36f}, 2},
        {{-.19f, .54f, .4f, -.1f, .63f, .412f}, 6},
        {{-.178f, .592f, .412f, -.148f, .622f, .418f}, 7},
        {{.1f, .54f, .4f, .19f, .63f, .412f}, 6},
        {{.112f, .592f, .412f, .142f, .622f, .418f}, 7},
        {{.17f, .47f, .4f, .24f, .515f, .41f}, 13},
        {{-.24f, .47f, .4f, -.17f, .515f, .41f}, 13},
        {{.22f, .06f, -.28f, .36f, .24f, -.06f}, 3},
        {{-.36f, .06f, -.28f, -.22f, .24f, -.06f}, 3},
        {{.2f, 0, -.22f, .36f, .06f, .06f}, 3},
        {{-.36f, 0, -.22f, -.2f, .06f, .06f}, 3},
        {{.1f, 0, .08f, .22f, .1f, .22f}, 3},
        {{-.22f, 0, .08f, -.1f, .1f, .22f}, 3}},
    {   // Nutmeg: a walking acorn
        {{-.25f, .15f, -.25f, .25f, .56f, .25f}, 4},
        {{-.31f, .56f, -.31f, .31f, .68f, .31f}, 5},
        {{-.23f, .68f, -.23f, .23f, .76f, .23f}, 5},
        {{-.035f, .76f, -.035f, .035f, .88f, .035f}, 15},
        {{.035f, .84f, -.04f, .15f, .9f, .04f}, 2},
        {{-.05f, .31f, .25f, .05f, .34f, .262f}, 15},
        {{-.17f, .38f, .25f, -.08f, .47f, .262f}, 6},
        {{-.158f, .432f, .262f, -.128f, .462f, .268f}, 7},
        {{.08f, .38f, .25f, .17f, .47f, .262f}, 6},
        {{.092f, .432f, .262f, .122f, .462f, .268f}, 7},
        {{.17f, .33f, .25f, .24f, .375f, .26f}, 13},
        {{-.24f, .33f, .25f, -.17f, .375f, .26f}, 13},
        {{.08f, .07f, -.06f, .18f, .15f, .06f}, 15},
        {{-.18f, .07f, -.06f, -.08f, .15f, .06f}, 15},
        {{.07f, 0, -.06f, .2f, .07f, .12f}, 15},
        {{-.2f, 0, -.06f, -.07f, .07f, .12f}, 15},
        {{.25f, .26f, -.06f, .32f, .4f, .06f}, 4},
        {{-.32f, .26f, -.06f, -.25f, .4f, .06f}, 4}},
    {   // Mochi: a white cat with blue eyes
        {{-.17f, .22f, -.38f, .17f, .48f, .12f}, 7},
        {{-.23f, .36f, .08f, .23f, .72f, .4f}, 7},
        {{-.1f, .39f, .4f, .1f, .49f, .45f}, 7},
        {{-.03f, .455f, .45f, .03f, .49f, .462f}, 10},
        {{-.045f, .4f, -.46f, .045f, .74f, -.38f}, 7},
        {{-.045f, .74f, -.46f, .045f, .82f, -.38f}, 14},
        {{.08f, .72f, .18f, .22f, .84f, .28f}, 7},
        {{-.22f, .72f, .18f, -.08f, .84f, .28f}, 7},
        {{.11f, .72f, .28f, .19f, .8f, .29f}, 10},
        {{-.19f, .72f, .28f, -.11f, .8f, .29f}, 10},
        {{.09f, .53f, .4f, .17f, .62f, .412f}, 11},
        {{-.17f, .53f, .4f, -.09f, .62f, .412f}, 11},
        {{.1f, .583f, .412f, .13f, .613f, .418f}, 7},
        {{-.13f, .583f, .412f, -.1f, .613f, .418f}, 7},
        {{.16f, .46f, .4f, .23f, .505f, .41f}, 13},
        {{-.23f, .46f, .4f, -.16f, .505f, .41f}, 13},
        {{.06f, 0, -.36f, .16f, .22f, -.26f}, 7},
        {{-.16f, 0, -.36f, -.06f, .22f, -.26f}, 7},
        {{.06f, 0, 0, .16f, .22f, .1f}, 7},
        {{-.16f, 0, 0, -.06f, .22f, .1f}, 7}},
    {   // Biscuit: a yellow duckling
        {{-.22f, .12f, -.32f, .22f, .42f, .12f}, 8},
        {{-.1f, .34f, -.4f, .1f, .46f, -.32f}, 8},
        {{-.19f, .4f, 0, .19f, .74f, .32f}, 8},
        {{-.035f, .74f, .1f, .035f, .84f, .18f}, 8},
        {{-.11f, .47f, .32f, .11f, .54f, .46f}, 9},
        {{-.09f, .44f, .32f, .09f, .47f, .42f}, 15},
        {{.22f, .18f, -.24f, .28f, .36f, .04f}, 8},
        {{-.28f, .18f, -.24f, -.22f, .36f, .04f}, 8},
        {{-.16f, .57f, .32f, -.07f, .66f, .332f}, 6},
        {{-.148f, .622f, .332f, -.118f, .652f, .338f}, 7},
        {{.07f, .57f, .32f, .16f, .66f, .332f}, 6},
        {{.082f, .622f, .332f, .112f, .652f, .338f}, 7},
        {{.13f, .5f, .32f, .2f, .545f, .33f}, 13},
        {{-.2f, .5f, .32f, -.13f, .545f, .33f}, 13},
        {{.07f, .05f, -.06f, .13f, .12f, 0}, 9},
        {{-.13f, .05f, -.06f, -.07f, .12f, 0}, 9},
        {{.05f, 0, -.06f, .18f, .05f, .14f}, 9},
        {{-.18f, 0, -.06f, -.05f, .05f, .14f}, 9}},
    {   // Pip: a baby penguin
        {{-.24f, .08f, -.22f, .24f, .46f, .18f}, 12},
        {{-.17f, .1f, .18f, .17f, .44f, .2f}, 7},
        {{-.23f, .46f, -.2f, .23f, .78f, .22f}, 12},
        {{-.19f, .48f, .22f, .19f, .7f, .232f}, 7},
        {{-.035f, .78f, -.02f, .035f, .86f, .06f}, 12},
        {{-.07f, .48f, .232f, .07f, .55f, .34f}, 9},
        {{.24f, .16f, -.1f, .31f, .46f, .06f}, 12},
        {{-.31f, .16f, -.1f, -.24f, .46f, .06f}, 12},
        {{-.16f, .57f, .232f, -.07f, .66f, .244f}, 6},
        {{-.148f, .622f, .244f, -.118f, .652f, .25f}, 7},
        {{.07f, .57f, .232f, .16f, .66f, .244f}, 6},
        {{.082f, .622f, .244f, .112f, .652f, .25f}, 7},
        {{.13f, .5f, .232f, .2f, .545f, .242f}, 13},
        {{-.2f, .5f, .232f, -.13f, .545f, .242f}, 13},
        {{.05f, 0, -.04f, .19f, .08f, .24f}, 9},
        {{-.19f, 0, -.04f, -.05f, .08f, .24f}, 9}},
};
static int critterOn = 0; // one bit per critter
const float PAT_TIME = 0.5f;
static bool patOn = false; // this world has a patting add-on
static C3D_Tex patTex[5];
static Vtx *patQuad = nullptr;
static void loadCritters() {
    critterOn = 0;
    if (FILE *f = fopen(CRITTER_FILE, "r")) {
        if (fscanf(f, "%d", &critterOn) != 1) critterOn = 0;
        fclose(f);
    }
}
static bool saveCritters() {
    FILE *f = fopen(CRITTER_FILE, "w");
    if (!f) return false;
    bool ok = fprintf(f, "%d\n", critterOn) > 0;
    fclose(f);
    return ok;
}
// copies 64x64 RGBA pixels into a texture, in the order the 3DS wants
static bool petTexture(C3D_Tex *tex, const unsigned char *skin, int size = 64) {
    if (!C3D_TexInit(tex, size, size, GPU_RGBA8)) return false;
    C3D_TexSetFilter(tex, GPU_NEAREST, GPU_NEAREST);
    u32 *out = (u32 *)tex->data;
    for (int y = 0; y < size; y++)
        for (int x = 0; x < size; x++) {
            const unsigned char *c = skin + (y * size + x) * 4;
            int m = 0;
            for (int b = 0; b < 3; b++) m |= ((x >> b) & 1) << (2 * b) | ((y >> b) & 1) << (2 * b + 1);
            out[((y / 8) * (size / 8) + x / 8) * 64 + m] = (u32)c[0] << 24 | c[1] << 16 | c[2] << 8 | (c[3] ? 255 : 0); // faint alpha would be cut out
        }
    C3D_TexFlush(tex);
    return true;
}
// finds open space near the spawn, so a mob is never stuck in a tree or inside the player
static void placePet(Pet &p, int i, const float *spawn, float far = 3) {
    for (int up = 1; up < 6; up++)
        for (int k = 0; k < 8; k++) {
            float a = (k + i) * 0.5f - 1, x = spawn[0] + sinf(a) * far, y = spawn[1] + up, z = spawn[2] + cosf(a) * far;
            if (!blocked(x, y, z)) { p.x = x; p.y = y; p.z = z; return; }
        }
    p.x = spawn[0]; p.y = spawn[1] + 2; p.z = spawn[2];
}
static void loadCritterPet(Pet &p, int id) {
    static unsigned char skin[64 * 64 * 4];
    for (int y = 0; y < 64; y++) // sixteen color stripes, 4 pixels wide
        for (int x = 0; x < 64; x++) {
            unsigned char *o = skin + (y * 64 + x) * 4;
            memcpy(o, critterPal[x / 4], 3);
            o[3] = 255;
        }
    p.shape = (Vtx *)malloc(32 * 36 * sizeof(Vtx));
    p.draw = (Vtx *)linearAlloc(32 * 36 * sizeof(Vtx));
    if (!p.shape || !p.draw || !petTexture(&p.tex, skin)) {
        free(p.shape); linearFree(p.draw); p.shape = p.draw = nullptr;
        return;
    }
    int n = 0;
    for (const Part &part : critterParts[id]) {
        if (part.b[3] <= part.b[0]) continue; // unused slot
        float u = (part.c * 4 + 2) / 64.0f;
        for (int f = 0; f < 6; f++) {
            int axis = f / 2, a1 = (axis + 1) % 3, a2 = (axis + 2) % 3;
            u8 light = axis == 1 ? (f & 1 ? 255 : 140) : axis == 0 ? 205 : 175; // same shading as other mobs
            const int q[6][2] = {{0,0}, {1,0}, {1,1}, {0,0}, {1,1}, {0,1}};
            for (int k = 0; k < 6; k++) {
                float pt[3];
                pt[axis] = part.b[axis + (f & 1) * 3];
                pt[a1] = part.b[a1 + q[k][0] * 3];
                pt[a2] = part.b[a2 + q[k][1] * 3];
                p.shape[n++] = {pt[0], pt[1], pt[2], u, 0.5f, light, light, light, 0};
            }
        }
    }
    p.count = n;
    snprintf(p.name, sizeof(p.name), "%s", critterNames[id]);
}
static void loadPatHand() {
    static unsigned char pix[5][64 * 64 * 4];
    patOn = false;
    for (const std::string &dir : worldDirs) {
        char path[128];
        snprintf(path, sizeof(path), "%s/pat.bin", dir.c_str());
        FILE *f = fopen(path, "rb");
        if (!f) continue;
        bool ok = fread(pix, sizeof(pix), 1, f) == 1;
        fclose(f);
        if (!ok || !(patQuad = (Vtx *)linearAlloc(6 * sizeof(Vtx)))) continue;
        int made = 0;
        while (made < 5 && petTexture(&patTex[made], pix[made])) made++;
        if (made == 5) { patOn = true; return; }
        while (made) C3D_TexDelete(&patTex[--made]);
        linearFree(patQuad);
        patQuad = nullptr;
    }
}
// the pet in the crosshair, or nullptr
static Pet *aimedPet(const float *eye, const float *aim, float reach) {
    if (inNether) return nullptr;
    Pet *best = nullptr;
    for (Pet &p : pets) {
        if (!p.count) continue;
        if (p.hidden) continue;
        float tall = 0, wide = 0;
        for (int i = 0; i < p.count; i++) {
            if (p.shape[i].y > tall) tall = p.shape[i].y;
            if (fabsf(p.shape[i].x) > wide) wide = fabsf(p.shape[i].x);
        }
        wide = wide < 0.35f ? 0.35f : wide > 0.9f ? 0.9f : wide;
        for (float t = 0.2f; t < reach; t += 0.1f) {
            float x = eye[0] + aim[0] * t - p.x, y = eye[1] + aim[1] * t - p.y, z = eye[2] + aim[2] * t - p.z;
            if (x * x + z * z < wide * wide && y > -0.1f && y < tall + 0.2f) { best = &p; reach = t; p.tall = tall; p.wide = wide; }
        }
    }
    return best;
}

static Pet *carried = nullptr; // the furniture you are moving
static void furniturePath(char *out, size_t size) {
    snprintf(out, size, "sdmc:/3ds/BlockWorld3D/w%u.furn", worldSeed);
}
// puts one more of a furniture model into the world
static Pet *addCopy(int model) {
    for (int i = FIRST_COPY; i < FIRST_COPY + FURN; i++) {
        Pet &c = pets[i];
        if (c.count && !c.hidden) continue;
        if (c.draw) linearFree(c.draw);
        c = pets[model]; // shares the model's shape and texture
        c.draw = (Vtx *)linearAlloc(c.count * sizeof(Vtx));
        if (!c.draw) { c.count = 0; return nullptr; }
        c.model = model;
        c.hidden = false;
        return &c;
    }
    return nullptr;
}
static bool placeCopy(int model, const float *pos, float yaw) {
    Pet *c = addCopy(model);
    if (!c) return false;
    c->x = pos[0]; c->y = pos[1]; c->z = pos[2]; c->yaw = yaw + 3.1416f;
    for (float d : {2.0f, 3.0f, 1.5f}) {
        float x = pos[0] + sinf(yaw) * d, z = pos[2] + cosf(yaw) * d;
        if (!blocked(x, pos[1], z)) { c->x = x; c->z = z; break; }
    }
    return true;
}
static void loadFurniture() {
    char path[64];
    furniturePath(path, sizeof(path));
    FILE *f = fopen(path, "r");
    if (!f) return;
    int i;
    float x, y, z, yaw;
    while (fscanf(f, "%d %f %f %f %f", &i, &x, &y, &z, &yaw) == 5)
        if (i >= 0 && i < PET_TYPES && pets[i].count && pets[i].still)
            if (Pet *c = addCopy(i)) { c->x = x; c->y = y; c->z = z; c->yaw = yaw; }
    fclose(f);
}
static void saveFurniture() {
    bool any = false;
    for (int i = 0; i < PET_TYPES; i++) any = any || (pets[i].count && pets[i].still);
    if (!any) return;
    char path[64];
    furniturePath(path, sizeof(path));
    if (FILE *f = fopen(path, "w")) {
        for (int i = FIRST_COPY; i < FIRST_COPY + FURN; i++) {
            const Pet &c = pets[i];
            if (c.count && !c.hidden) fprintf(f, "%d %f %f %f %f\n", c.model, c.x, c.y, c.z, c.yaw);
        }
        fclose(f);
    }
}
// keeps carried furniture in front of you, facing you
static void carryFurniture(const float *pos, float yaw) {
    if (!carried) return;
    float x = pos[0] + sinf(yaw) * 2, z = pos[2] + cosf(yaw) * 2;
    carried->yaw = yaw + 3.1416f;
    if (!blocked(x, pos[1], z)) { carried->x = x; carried->y = pos[1]; carried->z = z; carried->vy = 0; }
}

// scary add-on mobs hunt you. returns the damage done. diff 0 (Creative or Peaceful) keeps them calm
static int petAttacks(float dt, const float *pos, int diff, const char *&who) {
    int damage = 0;
    for (Pet &p : pets) {
        p.chase = false;
        if (!p.count || p.hidden || !p.bad) continue;
        if (p.cool > 0) p.cool -= dt;
        float dx = pos[0] - p.x, dz = pos[2] - p.z, dist = sqrtf(dx * dx + dz * dz);
        if (!diff || dist > 12) continue;
        p.chase = true;
        p.yaw = atan2f(dx, dz);
        p.wait = 2;
        if (dist < 1.2f && fabsf(pos[1] - p.y) < 1.5f && p.cool <= 0) {
            damage += diff + 1;
            who = p.name;
            p.cool = 1.3f;
        }
    }
    return damage;
}

static void loadPets(const float *spawn) {
    memset(pets, 0, sizeof(pets));
    carried = nullptr;
    int i = 0; // next free add-on mob slot
    for (size_t at = 0; at < worldDirs.size() * PET_TYPES && i < PET_TYPES; at++) {
        Pet &p = pets[i];
        char path[128], magic[4];
        if (worldDirs[at / PET_TYPES] == PACKS_DIR "/Sweet Potato Cat") continue; // no more picture cats (see sweetcat.h)
        snprintf(path, sizeof(path), "%s/mob%d.bin", worldDirs[at / PET_TYPES].c_str(), (int)(at % PET_TYPES));
        FILE *f = fopen(path, "rb");
        if (!f) continue;
        unsigned n = 0;
        static unsigned char skin[PET_TEX * PET_TEX * 4];
        if (fread(magic, 4, 1, f) == 1 && !memcmp(magic, "BWM2", 4) && fread(&n, 4, 1, f) == 1 && n && n <= (unsigned)PET_VERTS) {
            p.shape = (Vtx *)malloc(n * sizeof(Vtx));
            p.draw = (Vtx *)linearAlloc(n * sizeof(Vtx));
            bool ok = p.shape && p.draw;
            for (unsigned k = 0; ok && k < n; k++) {
                PetVtx v;
                ok = fread(&v, sizeof(v), 1, f) == 1;
                p.shape[k] = {v.x, v.y, v.z, v.u, v.v, 230, 230, 230, 0};
            }
            if (ok && fread(skin, sizeof(skin), 1, f) == 1 && petTexture(&p.tex, skin, PET_TEX)) {
                p.count = n;
                for (unsigned k = 0; k + 2 < n; k += 3) { // shade by which way each side faces
                    Vtx &a = p.shape[k], &b = p.shape[k + 1], &c = p.shape[k + 2];
                    float ux = c.x - a.x, uy = c.y - a.y, uz = c.z - a.z, vx = b.x - a.x, vy = b.y - a.y, vz = b.z - a.z;
                    float nx = uy * vz - uz * vy, ny = uz * vx - ux * vz, nz = ux * vy - uy * vx;
                    float len = sqrtf(nx * nx + ny * ny + nz * nz);
                    u8 light = ny > 0.5f * len ? 255 : ny < -0.5f * len ? 150 : fabsf(nx) > fabsf(nz) ? 195 : 225;
                    for (int q = 0; q < 3; q++) p.shape[k + q].r = p.shape[k + q].g = p.shape[k + q].b = light;
                }
                char mark[128]; // scary ones start farther away
                snprintf(mark, sizeof(mark), "%s/mob%d.bad", worldDirs[at / PET_TYPES].c_str(), (int)(at % PET_TYPES));
                if (FILE *m = fopen(mark, "r")) { p.bad = true; p.hp = 16; fclose(m); }
                placePet(p, i, spawn, p.bad ? 15 : 3);
            }
        }
        fclose(f);
        if (!p.count) { free(p.shape); linearFree(p.draw); p.shape = p.draw = nullptr; }
        else {
            strcpy(p.name, "Add-on mob");
            snprintf(path, sizeof(path), "%s/mob%d.txt", worldDirs[at / PET_TYPES].c_str(), (int)(at % PET_TYPES));
            if (FILE *n = fopen(path, "r")) {
                if (!fgets(p.name, sizeof(p.name), n)) strcpy(p.name, "Add-on mob");
                fclose(n);
            }
            snprintf(path, sizeof(path), "%s/mob%d.fur", worldDirs[at / PET_TYPES].c_str(), (int)(at % PET_TYPES));
            if (FILE *m = fopen(path, "r")) { p.still = p.hidden = true; fclose(m); } // only its copies show
            i++;
        }
    }
    loadFurniture();
    loadPatHand();
    loadCritters();
    int on = worldCritters < 0 ? critterOn : worldCritters;
    for (int i = 0; i < CRITTERS; i++) {
        Pet &p = pets[PET_TYPES + i];
        if (!(on & (1 << i))) continue;
        loadCritterPet(p, i);
        if (p.count) placePet(p, i + 1, spawn);
    }
}
static void updatePets(float dt) {
    for (Pet &p : pets) {
        if (!p.count || p.hidden || &p == carried) continue;
        if (p.still) p.wait = 0; // furniture only falls
        else if ((p.wait -= dt) <= 0) { p.wait = 2 + rand() % 4; p.yaw = (rand() % 628) / 100.0f; }
        if (p.pat > 0) p.pat -= dt;
        float speed = !p.still && p.wait > 1.5f && p.pat <= 0 ? (p.chase ? 1.8f : 0.8f) : 0; // walk, then rest a moment (or enjoy a pat)
        float nx = p.x + sinf(p.yaw) * speed * dt, nz = p.z + cosf(p.yaw) * speed * dt;
        bool ground = blocked(p.x, p.y - 0.1f, p.z), bumped = false;
        if (!blocked(nx, p.y, p.z)) p.x = nx; else bumped = true;
        if (!blocked(p.x, p.y, nz)) p.z = nz; else bumped = true;
        if (bumped && ground && speed > 0) p.vy = 7;
        p.vy -= 20 * dt;
        float ny = p.y + p.vy * dt;
        if (ny < H - 2 && !blocked(p.x, ny, p.z)) p.y = ny;
        else p.vy = 0;
    }
}
// draws each mob with its own skin, then puts the world's buffer and texture back
static void drawPets(C3D_BufInfo *buffers, Vtx *world, C3D_Tex *worldTex, float camYaw) {
    for (Pet &p : pets) {
        if (!p.count || p.hidden) continue;
        float s = sinf(p.yaw), c = cosf(p.yaw);
        float squish = p.pat > 0 ? sinf((1 - p.pat / PAT_TIME) * 3.1416f) : 0;
        float flat = 1 - 0.2f * squish, fat = 1 + 0.1f * squish;
        for (int i = 0; i < p.count; i++) {
            Vtx v = p.shape[i];
            float x = v.x * fat, z = v.z * fat;
            v.x = p.x + x * c + z * s; v.y = p.y + v.y * flat; v.z = p.z - x * s + z * c;
            p.draw[i] = v;
        }
        GSPGPU_FlushDataCache(p.draw, p.count * sizeof(Vtx));
        BufInfo_Init(buffers);
        BufInfo_Add(buffers, p.draw, sizeof(Vtx), 3, 0x210);
        C3D_SetBufInfo(buffers);
        C3D_TexBind(0, &p.tex);
        C3D_DrawArrays(GPU_TRIANGLES, 0, p.count);
    }
    for (Pet &p : pets) { // the patting hand, always facing you
        if (!patOn || !p.count || p.hidden || p.pat <= 0) continue;
        float t = 1 - p.pat / PAT_TIME;
        float height = p.tall + 0.35f > 2.3f ? 2.3f : p.tall + 0.35f;
        float y = p.y + height - 0.25f * sinf(t * 3.1416f), half = 0.35f;
        float rx = cosf(camYaw) * half, rz = -sinf(camYaw) * half;
        const int corner[6][2] = {{0,0}, {1,0}, {1,1}, {0,0}, {1,1}, {0,1}};
        for (int k = 0; k < 6; k++) {
            int u = corner[k][0], v = corner[k][1], side = u ? 1 : -1;
            patQuad[k] = {p.x + rx * side, y + (v ? half : -half), p.z + rz * side, (float)u, (float)v, 255, 255, 255, 0};
        }
        GSPGPU_FlushDataCache(patQuad, 6 * sizeof(Vtx));
        BufInfo_Init(buffers);
        BufInfo_Add(buffers, patQuad, sizeof(Vtx), 3, 0x210);
        C3D_SetBufInfo(buffers);
        int frame = (int)(t * 5);
        C3D_TexBind(0, &patTex[frame > 4 ? 4 : frame < 0 ? 0 : frame]);
        C3D_DrawArrays(GPU_TRIANGLES, 0, 6);
        break; // one hand buffer, one hand at a time
    }
    BufInfo_Init(buffers);
    BufInfo_Add(buffers, world, sizeof(Vtx), 3, 0x210);
    C3D_SetBufInfo(buffers);
    C3D_TexBind(0, worldTex);
}
static void freePets() {
    saveFurniture();
    carried = nullptr;
    if (patOn) {
        for (C3D_Tex &t : patTex) C3D_TexDelete(&t);
        linearFree(patQuad);
        patQuad = nullptr;
        patOn = false;
    }
    for (int i = FIRST_COPY; i < FIRST_COPY + FURN; i++) { // copies only own their draw buffer
        if (pets[i].draw) linearFree(pets[i].draw);
        pets[i].draw = nullptr;
        pets[i].count = 0;
    }
    for (Pet &p : pets) {
        if (!p.count) continue;
        free(p.shape);
        linearFree(p.draw);
        C3D_TexDelete(&p.tex);
        p.count = 0;
    }
}
}
