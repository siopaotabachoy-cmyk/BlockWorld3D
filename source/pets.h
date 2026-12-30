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
                                    {255,215,80}, {245,140,40}, {245,145,180}, {70,150,230}, {55,65,105}};
struct Part { float b[6]; int c; };
static const Part critterParts[CRITTERS][12] = {
    {   // Puddle: a blue blob with a water drop on top
        {{-.35f,0,-.3f, .35f,.45f,.3f}, 0}, {{-.22f,.02f,.3f, .22f,.2f,.32f}, 1},
        {{-.08f,.45f,-.08f, .08f,.58f,.08f}, 0}, {{-.04f,.58f,-.04f, .04f,.68f,.04f}, 1},
        {{-.2f,.26f,.3f, -.1f,.36f,.32f}, 6}, {{.1f,.26f,.3f, .2f,.36f,.32f}, 6}},
    {   // Sprig: a little frog with a leaf
        {{-.3f,.1f,-.25f, .3f,.5f,.25f}, 2}, {{-.3f,0,-.1f, -.12f,.1f,.32f}, 3}, {{.12f,0,-.1f, .3f,.1f,.32f}, 3},
        {{-.28f,.5f,.02f, -.08f,.68f,.22f}, 7}, {{.08f,.5f,.02f, .28f,.68f,.22f}, 7},
        {{-.22f,.55f,.22f, -.14f,.63f,.24f}, 6}, {{.14f,.55f,.22f, .22f,.63f,.24f}, 6},
        {{-.04f,.5f,-.2f, .04f,.78f,-.12f}, 3}},
    {   // Nutmeg: a walking acorn
        {{-.26f,.14f,-.26f, .26f,.55f,.26f}, 4}, {{-.32f,.55f,-.32f, .32f,.72f,.32f}, 5},
        {{-.04f,.72f,-.04f, .04f,.84f,.04f}, 5}, {{-.18f,0,-.06f, -.06f,.14f,.1f}, 5}, {{.06f,0,-.06f, .18f,.14f,.1f}, 5},
        {{-.16f,.36f,.26f, -.08f,.46f,.28f}, 6}, {{.08f,.36f,.26f, .16f,.46f,.28f}, 6}},
    {   // Mochi: a white cat with blue eyes
        {{-.05f,.2f,-.42f, .05f,.6f,-.32f}, 7}, {{-.2f,.08f,-.32f, .2f,.36f,.1f}, 7},
        {{-.18f,0,.0f, -.06f,.08f,.14f}, 7}, {{.06f,0,.0f, .18f,.08f,.14f}, 7},
        {{-.26f,.3f,-.02f, .26f,.7f,.32f}, 7}, {{-.26f,.7f,.1f, -.1f,.84f,.2f}, 10}, {{.1f,.7f,.1f, .26f,.84f,.2f}, 10},
        {{-.18f,.48f,.32f, -.08f,.58f,.34f}, 11}, {{.08f,.48f,.32f, .18f,.58f,.34f}, 11},
        {{-.04f,.4f,.32f, .04f,.45f,.34f}, 10}},
    {   // Biscuit: a yellow duckling
        {{-.22f,.08f,-.3f, .22f,.38f,.18f}, 8}, {{-.28f,.14f,-.2f, -.22f,.3f,.08f}, 8}, {{.22f,.14f,-.2f, .28f,.3f,.08f}, 8},
        {{-.16f,0,0, -.06f,.08f,.16f}, 9}, {{.06f,0,0, .16f,.08f,.16f}, 9},
        {{-.2f,.38f,-.06f, .2f,.72f,.26f}, 8}, {{-.04f,.72f,.04f, .04f,.82f,.12f}, 8},
        {{-.14f,.54f,.26f, -.07f,.62f,.28f}, 6}, {{.07f,.54f,.26f, .14f,.62f,.28f}, 6},
        {{-.1f,.43f,.26f, .1f,.52f,.38f}, 9}},
    {   // Pip: a baby penguin
        {{-.26f,.08f,-.22f, .26f,.7f,.2f}, 12}, {{-.32f,.2f,-.1f, -.26f,.52f,.06f}, 12}, {{.26f,.2f,-.1f, .32f,.52f,.06f}, 12},
        {{-.18f,.1f,.2f, .18f,.46f,.22f}, 7}, {{-.2f,.46f,.2f, .2f,.64f,.22f}, 1},
        {{-.14f,.52f,.22f, -.07f,.6f,.24f}, 6}, {{.07f,.52f,.22f, .14f,.6f,.24f}, 6},
        {{-.07f,.42f,.22f, .07f,.49f,.34f}, 9},
        {{-.2f,0,-.04f, -.06f,.08f,.26f}, 9}, {{.06f,0,-.04f, .2f,.08f,.26f}, 9}},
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
    p.shape = (Vtx *)malloc(12 * 36 * sizeof(Vtx));
    p.draw = (Vtx *)linearAlloc(12 * 36 * sizeof(Vtx));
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
            u8 light = axis == 1 ? (f & 1 ? 255 : 150) : axis == 0 ? 205 : 230;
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
