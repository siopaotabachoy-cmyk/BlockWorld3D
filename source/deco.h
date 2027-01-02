#pragma once
// Anvil, name tag, sign, item frame, sapling, ladder and stairs. Include after rails.h (and dog.h).
// Like rails, they are a RUG with a mark in "off", so old world saves stay as they are.
namespace bw {

enum { NODECO, ANVIL, NAMETAG, SIGN, FRAME, SAPLING, LADDER, STAIRS, STONESTAIRS, FIREPLACE, CHIMNEY, FLOWERBOX, BRICKROOF, LATTICE, SHUTTER, BOOKPILE, FAIRYLIGHTS, AWNING, WINDCHIME, TEACUP, CAKESTAND, DECOKINDS }; // NAMETAG is only an item
const int FIREOFF = 120, BOXOFF = 124, CHIMOFF = 128; // fireplace and flower box add the side they face
const int CAKE = DECOKINDS; // cake is a treat, so it has no stock here
const int ANVILOFF = 30, SIGNOFF = 10, FRAMEOFF = 20, MAXNOTE = 48, NAMEV = 6000;
struct Note { bool used; int x, y, z, item; char text[41]; int faces; Vtx face[6]; };
static Note notes[MAXNOTE];
static int decoStock[DECOKINDS], decoMode; // decoMode: what R places, 0 = nothing
static char tagName[17];           // the named tag you are holding, "" = none
static char dogName[DOGS][17];
static bool framesReady; // false until the frame pictures are made
static const int FACEDIR[4][2] = {{0, 1}, {1, 0}, {0, -1}, {-1, 0}};

static int decoAt(int x, int y, int z) {
    if (x < 0 || y < 0 || z < 0 || x >= W || y >= H || z >= D || map[x][y][z] != RUG) return NODECO;
    const int m = off[x][y][z];
    if (isCake(m)) return CAKE;
    if (m >= FIREOFF && m < FIREOFF + 4) return FIREPLACE;
    if (m >= BOXOFF && m < BOXOFF + 4) return FLOWERBOX;
    if (m == CHIMOFF) return CHIMNEY;
    if (isSapling(m)) return SAPLING;
    if (isLadder(m)) return LADDER;
    if (m >= ROOFOFF && m < ROOFOFF + 4) return BRICKROOF;
    if (m >= PANEOFF && m < PANEOFF + 4) return LATTICE;
    if (m >= SHUTOFF && m < SHUTOFF + 4) return SHUTTER;
    if (m >= BOOKOFF && m < BOOKOFF + 4) return BOOKPILE;
    if (m >= LIGHTOFF && m < LIGHTOFF + 4) return FAIRYLIGHTS;
    if (m >= AWNOFF && m < AWNOFF + 4) return AWNING;
    if (m >= CHIMEOFF && m < CHIMEOFF + 4) return WINDCHIME;
    if (m >= TEAOFF && m < TEAOFF + 4) return TEACUP;
    if (m >= STANDOFF && m < STANDOFF + 4) return CAKESTAND;
    if (isStair(m)) return m < STAIROFF + 4 ? STAIRS : STONESTAIRS;
    return m == ANVILOFF ? ANVIL : m >= SIGNOFF && m < SIGNOFF + 4 ? SIGN : m >= FRAMEOFF && m < FRAMEOFF + 4 ? FRAME : NODECO;
}
static Note *noteAt(int x, int y, int z) {
    for (Note &o : notes)
        if (o.used && o.x == x && o.y == y && o.z == z) return &o;
    return nullptr;
}
static Note *addNote(int x, int y, int z) {
    Note *o = noteAt(x, y, z);
    for (int i = 0; !o && i < MAXNOTE; i++)
        if (!notes[i].used || !decoAt(notes[i].x, notes[i].y, notes[i].z)) o = &notes[i];
    if (o) *o = {true, x, y, z, 0, "", 0, {}};
    return o;
}
// opens the 3DS keyboard. false if it was cancelled or left empty
static bool askText(const char *hint, char *out, int size) {
    SwkbdState kb;
    char in[41] = "";
    swkbdInit(&kb, SWKBD_TYPE_NORMAL, 2, size - 1);
    swkbdSetHintText(&kb, hint);
    swkbdSetInitialText(&kb, out);
    if (swkbdInputText(&kb, in, size) != SWKBD_BUTTON_RIGHT || !in[0]) return false;
    snprintf(out, size, "%s", in);
    return true;
}
// keeps the front of a block to show in its frame. call outside of world meshing
static void frameFill(Note &o, int item) {
    static Vtx v[HELDV];
    o.item = item;
    o.faces = 0;
    if (!item) return;
    const int count = heldMesh(v, item);
    for (int i = 0; i + 5 < count && !o.faces; i += 3)
        if (fabsf(v[i].z + 0.5f) < 0.01f && fabsf(v[i + 1].z + 0.5f) < 0.01f && fabsf(v[i + 2].z + 0.5f) < 0.01f) {
            memcpy(o.face, v + i, sizeof(o.face));
            o.faces = 6;
        }
}
static void saveDeco(unsigned seed) {
    char path[64];
    snprintf(path, sizeof(path), "sdmc:/3ds/BlockWorld3D/w%u.deco", seed);
    if (FILE *f = fopen(path, "w")) {
        fprintf(f, "%d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d\n%s\n", decoStock[ANVIL], decoStock[NAMETAG], decoStock[SIGN], decoStock[FRAME],
                decoStock[SAPLING], decoStock[LADDER], decoStock[STAIRS], decoStock[STONESTAIRS], decoStock[FIREPLACE], decoStock[CHIMNEY], decoStock[FLOWERBOX], decoStock[BRICKROOF], decoStock[LATTICE], decoStock[SHUTTER], decoStock[BOOKPILE],
                decoStock[FAIRYLIGHTS], decoStock[AWNING], decoStock[WINDCHIME], decoStock[TEACUP], decoStock[CAKESTAND], tagName);
        // dog names, in the same order as the dog file keeps your dogs
        int n = 0;
        for (int i = 0; i < DOGS; i++)
            if (dogs[i].there && dogs[i].tame) fprintf(f, "%s\n", dogName[i]), n++;
        for (; n < DOGS; n++) fprintf(f, "\n");
        for (const Note &o : notes)
            if (o.used) fprintf(f, "%d %d %d %d %s\n", o.x, o.y, o.z, o.item, o.text);
        fclose(f);
    }
}
static void loadDeco(unsigned seed) {
    memset(notes, 0, sizeof(notes));
    memset(decoStock, 0, sizeof(decoStock));
    memset(dogName, 0, sizeof(dogName));
    decoMode = 0;
    framesReady = false;
    tagName[0] = 0;
    char path[64], line[96];
    snprintf(path, sizeof(path), "sdmc:/3ds/BlockWorld3D/w%u.deco", seed);
    if (FILE *f = fopen(path, "r")) {
        if (fgets(line, sizeof(line), f)) sscanf(line, "%d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d", &decoStock[ANVIL], &decoStock[NAMETAG], &decoStock[SIGN], &decoStock[FRAME], // older saves stop at 4
                                            &decoStock[SAPLING], &decoStock[LADDER], &decoStock[STAIRS], &decoStock[STONESTAIRS],
                                            &decoStock[FIREPLACE], &decoStock[CHIMNEY], &decoStock[FLOWERBOX],
                                            &decoStock[BRICKROOF], &decoStock[LATTICE], &decoStock[SHUTTER], &decoStock[BOOKPILE],
                                            &decoStock[FAIRYLIGHTS], &decoStock[AWNING],
                                            &decoStock[WINDCHIME], &decoStock[TEACUP], &decoStock[CAKESTAND]);
        if (fgets(line, sizeof(line), f)) sscanf(line, "%16[^\n]", tagName);
        for (int i = 0; i < DOGS; i++)
            if (fgets(line, sizeof(line), f)) sscanf(line, "%16[^\n]", dogName[i]);
        for (int i = 0; i < MAXNOTE && fgets(line, sizeof(line), f);) {
            Note &o = notes[i];
            if (sscanf(line, "%d %d %d %d %40[^\n]", &o.x, &o.y, &o.z, &o.item, o.text) >= 4) o.used = true, i++;
        }
        fclose(f);
    }
}
// call after the world is loaded: draws what is in each frame
static void loadFrames() {
    for (Note &o : notes)
        if (o.used && o.item > 0 && o.item < TYPES && decoAt(o.x, o.y, o.z) == FRAME) frameFill(o, o.item);
}
// one step bigger; after the last step it becomes a tree, if there is room
static bool growSapling(int x, int y, int z) {
    if (off[x][y][z] < SAPOFF + SAPSTAGES - 1) return off[x][y][z]++, true;
    const int tall = 4 + rand() % 2;
    if (y + tall + 2 >= H) return false;
    for (int i = 1; i <= tall; i++)
        if (map[x][y + i][z] != AIR && map[x][y + i][z] != LEAF) return false;
    for (int dx = -2; dx <= 2; dx++)
        for (int dz = -2; dz <= 2; dz++)
            for (int dy = -1; dy <= 2; dy++) {
                const int cx = x + dx, cy = y + tall + dy, cz = z + dz;
                if (dx * dx + dz * dz + dy * dy * 2 > 6 || cx < 0 || cx >= W || cz < 0 || cz >= D || map[cx][cy][cz] != AIR) continue;
                map[cx][cy][cz] = LEAF;
                off[cx][cy][cz] = 0;
            }
    for (int i = 0; i < tall; i++) { map[x][y + i][z] = WOOD; off[x][y + i][z] = 0; }
    return true;
}
// places the thing you picked. c: the empty cell, wall: the block you aimed at
static bool placeDeco(const int *c, const int *wall, float yaw) {
    const int x = c[0], y = c[1], z = c[2], kind = decoMode;
    if (!kind || !decoStock[kind] || x < 0 || z < 0 || x >= W || z >= D || y < 1 || y >= H || map[x][y][z] != AIR) return false;
    int mark = ANVILOFF;
    if (kind == FRAME) { // on the side of a block
        int d = 0;
        while (d < 4 && !(x - wall[0] == FACEDIR[d][0] && z - wall[2] == FACEDIR[d][1] && y == wall[1])) d++;
        if (d == 4 || !isCube(get(wall[0], wall[1], wall[2]))) return false;
        mark = FRAMEOFF + d;
    } else if (kind == SAPLING) {
        const int under = get(x, y - 1, z);
        if (under != GRASS && under != DIRT) return false;
        mark = SAPOFF;
    } else if (kind == LADDER) { // on the side of a block
        int d = 0;
        while (d < 4 && !(x - wall[0] == BUILDDIR[d][0] && z - wall[2] == BUILDDIR[d][1] && y == wall[1])) d++;
        if (d == 4 || !isCube(get(wall[0], wall[1], wall[2]))) return false;
        mark = LADDEROFF + d;
    } else if (kind == FLOWERBOX) { // on the side of a block
        int d = 0;
        while (d < 4 && !(x - wall[0] == FACEDIR[d][0] && z - wall[2] == FACEDIR[d][1] && y == wall[1])) d++;
        if (d == 4 || !isCube(get(wall[0], wall[1], wall[2]))) return false;
        mark = BOXOFF + d;
    } else if (kind == CHIMNEY) { // on a block, or on top of another chimney
        if (!isCube(get(x, y - 1, z)) && decoAt(x, y - 1, z) != CHIMNEY) return false;
        mark = CHIMOFF;
    } else if (kind == FIREPLACE) { // it faces you
        if (!isCube(get(x, y - 1, z))) return false;
        const float sx = -sinf(yaw), sz = -cosf(yaw);
        mark = FIREOFF + (fabsf(sx) > fabsf(sz) ? (sx > 0 ? 1 : 3) : (sz > 0 ? 0 : 2));
    } else if (kind >= WINDCHIME) {
        if (kind == WINDCHIME ? !(y + 1 < H && isCube(get(x, y + 1, z))) : !isCube(get(x, y - 1, z))) return false;
        const float sx = -sinf(yaw), sz = -cosf(yaw);
        mark = (kind == WINDCHIME ? CHIMEOFF : kind == TEACUP ? TEAOFF : STANDOFF) + (fabsf(sx) > fabsf(sz) ? (sx > 0 ? 1 : 3) : (sz > 0 ? 0 : 2));
    } else if (kind >= BRICKROOF) {
        const float sx = sinf(yaw), sz = cosf(yaw);
        const int away = fabsf(sx) > fabsf(sz) ? (sx > 0 ? 1 : 3) : (sz > 0 ? 0 : 2), toward = (away + 2) % 4;
        if (kind == BRICKROOF) mark = ROOFOFF + away;
        else if (kind == LATTICE) mark = PANEOFF + toward;
        else if (kind == BOOKPILE) {
            if (!isCube(get(x, y - 1, z))) return false;
            mark = BOOKOFF + toward;
        } else if (kind == FAIRYLIGHTS) { // under a block, or next to more lights
            bool held = y + 1 < H && isCube(get(x, y + 1, z));
            for (int i = 0; i < 4; i++) held = held || decoAt(x + FACEDIR[i][0], y, z + FACEDIR[i][1]) == FAIRYLIGHTS;
            if (!held) return false;
            mark = LIGHTOFF + toward;
        } else { // shutter and awning go on the side of a block
            int d = 0;
            while (d < 4 && !(x - wall[0] == FACEDIR[d][0] && z - wall[2] == FACEDIR[d][1] && y == wall[1])) d++;
            if (d == 4 || !isCube(get(wall[0], wall[1], wall[2]))) return false;
            mark = (kind == SHUTTER ? SHUTOFF : AWNOFF) + d;
        }
    } else if (kind >= STAIRS) { // climbs away from you
        const float sx = sinf(yaw), sz = cosf(yaw);
        mark = STAIROFF + (kind == STONESTAIRS ? 4 : 0) + (fabsf(sx) > fabsf(sz) ? (sx > 0 ? 1 : 3) : (sz > 0 ? 0 : 2));
    } else {
        if (!isCube(get(x, y - 1, z))) return false;
        const float sx = -sinf(yaw), sz = -cosf(yaw); // it faces you
        if (kind == SIGN) mark = SIGNOFF + (fabsf(sx) > fabsf(sz) ? (sx > 0 ? 1 : 3) : (sz > 0 ? 0 : 2));
    }
    if (kind < SAPLING && kind != ANVIL && !addNote(x, y, z)) return false; // only signs and frames need one
    map[x][y][z] = RUG;
    off[x][y][z] = mark;
    decoStock[kind]--;
    return true;
}
// call just before a block is cleared: gives it back, with whatever was in the frame
static bool takeDeco(int x, int y, int z, bool creative, int *have) {
    const int kind = decoAt(x, y, z);
    if (!kind) return false;
    if (kind == CAKE) return off[x][y][z] = 0, true; // like Minecraft, broken cake drops nothing
    if (Note *o = noteAt(x, y, z)) {
        if (!creative && o->item > 0 && o->item < TYPES) have[o->item]++;
        o->used = false;
    }
    if (!creative) decoStock[kind]++;
    off[x][y][z] = 0;
    return true;
}
// 3 x 5 letters, five octal digits, top row first
static int glyph35(char c) {
    static const int abc[26] = {025755, 065656, 034443, 065556, 074647, 074644, 034553, 055755, 072227, 011152, 055655, 044447, 057755,
                                065555, 025552, 065644, 025563, 065655, 034216, 072222, 055557, 055552, 055775, 055255, 055222, 071247};
    static const int num[10] = {075557, 026227, 061247, 061216, 055711, 074616, 034652, 071222, 025252, 025316};
    if (isalpha((unsigned char)c)) return abc[toupper((unsigned char)c) - 'A'];
    if (isdigit((unsigned char)c)) return num[c - '0'];
    const char *marks = ".,!?'-:()<>+_^/=*";
    static const int art[17] = {000002, 000024, 022202, 061202, 022000, 000700, 002020, 012221, 042224, 012421, 042124, 002720, 000007, 025000, 011244, 007070, 005250};
    const char *at = c ? strchr(marks, c) : nullptr;
    return at ? art[at - marks] : 0;
}
// one line of letters, centered on (cx, cz) and running toward (rx, rz)
static void textLine(Vtx *v, int &n, int max, const char *s, int len, float cx, float top, float cz, float rx, float rz, float px, u8 shade, u8 lit) {
    const float tu = (23 % 4 * 16 + 8) / 64.0f, tv = 1 - (23 / 4 * 16 + 8) / 512.0f; // the white tile
    const float start = -(len * 4 - 1) * px / 2;
    for (int i = 0; i < len; i++) {
        const int g = glyph35(s[i]);
        for (int row = 0; row < 5; row++)
            for (int col = 0; col < 3; col++) {
                if (!((g >> ((4 - row) * 3 + 2 - col)) & 1) || n + 6 > max) continue;
                const float a = start + (i * 4 + col) * px, b = a + px, hi = top - row * px, lo = hi - px;
                const float q[6][2] = {{a, lo}, {b, lo}, {b, hi}, {a, lo}, {b, hi}, {a, hi}};
                for (auto &k : q) v[n++] = {cx + rx * k[0], k[1], cz + rz * k[0], tu, tv, shade, shade, shade, lit};
            }
    }
}
// sapling, ladder and stairs. stage is only for the sapling (0..2)
static void shapeMesh(Vtx *v, int &n, int max, int kind, int stage, float cx, float y, float cz, float s, float c, u8 lit) {
    auto box = [&](float x0, float y0, float z0, float x1, float y1, float z1, int r, int g, int b) {
        const float lo[3] = {x0, y0, z0}, hi[3] = {x1, y1, z1};
        railBox(v, n, max, cx, y, cz, s, c, 0, lo, hi, r, g, b, lit);
    };
    if (kind == SAPLING) {
        const float g = 0.6f + 0.2f * stage; // bigger each step
        box(-0.05f, 0, -0.05f, 0.05f, 0.45f * g, 0.05f, 110, 80, 45);
        box(-0.26f * g, 0.30f * g, -0.26f * g, 0.26f * g, 0.60f * g, 0.26f * g, 240, 155, 190);
        box(-0.16f * g, 0.60f * g, -0.16f * g, 0.16f * g, 0.85f * g, 0.16f * g, 250, 178, 208);
    } else if (kind == LADDER) {
        for (int e = -1; e <= 1; e += 2) box(e * 0.34f - 0.05f, 0, -0.50f, e * 0.34f + 0.05f, 1, -0.41f, 126, 90, 52);
        for (int i = 0; i < 4; i++) box(-0.29f, 0.09f + i * 0.25f, -0.49f, 0.29f, 0.16f + i * 0.25f, -0.43f, 184, 142, 90);
    } else {
        const int r = kind == STAIRS ? 170 : 130, g = kind == STAIRS ? 132 : 130, b = kind == STAIRS ? 80 : 136;
        box(-0.5f, 0, -0.5f, 0.5f, 0.5f, 0.5f, r, g, b);
        box(-0.5f, 0.5f, 0, 0.5f, 1, 0.5f, r + 10, g + 10, b + 10);
    }
}
#include "decoart.h"
static void decoMesh(Vtx *v, int &n, int max, int x, int y, int z, u8 lit) {
    const int kind = decoAt(x, y, z), d = off[x][y][z] % 10 % 4;
    const float s = kind == ANVIL ? 0 : (float)FACEDIR[d][0], c = kind == ANVIL ? 1 : (float)FACEDIR[d][1];
    const float cx = x + 0.5f, cz = z + 0.5f;
    auto box = [&](float x0, float y0, float z0, float x1, float y1, float z1, int r, int g, int b) {
        const float lo[3] = {x0, y0, z0}, hi[3] = {x1, y1, z1};
        railBox(v, n, max, cx, y, cz, s, c, 0, lo, hi, r, g, b, lit);
    };
    if (kind == CAKE) { // each slice takes a piece off one side
        const float left = -0.44f + (off[x][y][z] - CAKEOFF) * 0.88f / CAKESLICES;
        auto part = [&](float x0, float y0, float z0, float x1, float y1, float z1, int r, int g, int b) {
            const float lo[3] = {x0, y0, z0}, hi[3] = {x1, y1, z1};
            railBox(v, n, max, cx, y, cz, 0, 1, 0, lo, hi, r, g, b, lit);
        };
        part(left, 0, -0.44f, 0.44f, 0.36f, 0.44f, 182, 110, 58);
        part(left, 0.36f, -0.44f, 0.44f, 0.50f, 0.44f, 252, 246, 240);
        for (int i = 0; i < 7; i++) { // cherries go with their slice
            const float px = -0.34f + i * 0.113f, pz = i % 2 ? 0.20f : -0.18f;
            if (px - 0.05f >= left) part(px - 0.05f, 0.50f, pz - 0.05f, px + 0.05f, 0.57f, pz + 0.05f, 214, 44, 54);
        }
    } else if (kind >= FIREPLACE) decoArt(v, n, max, kind, cx, y, cz, s, c, lit, kind == CHIMNEY && decoAt(x, y + 1, z) == CHIMNEY);
    else if (kind >= SAPLING) shapeMesh(v, n, max, kind, off[x][y][z] - SAPOFF, cx, y, cz, s, c, lit);
    else if (kind == ANVIL) {
        box(-0.36f, 0, -0.38f, 0.36f, 0.20f, 0.38f, 74, 74, 78);
        box(-0.28f, 0.20f, -0.30f, 0.28f, 0.28f, 0.30f, 68, 68, 72);
        box(-0.18f, 0.28f, -0.24f, 0.18f, 0.60f, 0.24f, 62, 62, 66);
        box(-0.31f, 0.60f, -0.50f, 0.31f, 1.0f, 0.50f, 80, 80, 86);
    } else if (kind == SIGN) {
        box(-0.06f, 0, -0.05f, 0.06f, 0.45f, 0.05f, 110, 82, 46);
        box(-0.48f, 0.45f, -0.06f, 0.48f, 1.0f, 0.06f, 188, 152, 94);
        const Note *o = noteAt(x, y, z);
        if (!o) return;
        const char *t = o->text;
        for (int row = 0; row < 4 && *t; row++) { // wraps at spaces, 10 letters a line
            while (*t == ' ') t++;
            int len = strlen(t);
            if (len > 10) {
                len = 10;
                while (len > 0 && t[len] != ' ') len--;
                if (!len) len = 10;
            }
            textLine(v, n, max, t, len, cx + s * 0.064f, y + 0.975f - row * 0.13f, cz + c * 0.064f, -c, s, 0.022f, 20, lit);
            t += len;
        }
    } else if (kind == FRAME) {
        box(-0.36f, 0.14f, -0.50f, 0.36f, 0.86f, -0.45f, 150, 84, 50);
        for (int e = -1; e <= 1; e += 2) {
            box(e * 0.34f - 0.04f, 0.12f, -0.50f, e * 0.34f + 0.04f, 0.88f, -0.42f, 196, 170, 110);
            box(-0.30f, 0.50f + e * 0.34f - 0.04f, -0.50f, 0.30f, 0.50f + e * 0.34f + 0.04f, -0.42f, 196, 170, 110);
        }
        const Note *o = noteAt(x, y, z);
        for (int i = 0; o && i < o->faces && n < max; i++) {
            Vtx q = o->face[i];
            const float lx = -q.x * 0.55f, lz = -0.44f, ly = 0.5f + q.y * 0.55f;
            q.x = cx + lz * s + lx * c, q.y = y + ly, q.z = cz + lz * c - lx * s;
            v[n++] = q;
        }
    }
}
// names floating over your dogs, turned to the camera
static int dogNameMesh(Vtx *v, float camYaw) {
    int n = 0;
    for (int i = 0; i < DOGS; i++) {
        const Dog &d = dogs[i];
        if (d.there && d.tame && dogName[i][0])
            textLine(v, n, NAMEV, dogName[i], strlen(dogName[i]), d.x, d.y + 1.3f, d.z, cosf(camYaw), -sinf(camYaw), 0.035f, 255, 255);
    }
    return n;
}
}
