#pragma once
// Creative-style inventory with tabs. Include after pets.h
#include <png.h>
#include <sys/stat.h>
#include <dirent.h>
#include <strings.h>
namespace bw {
struct Inv {
    int *have, *pick, *hunger, *sticks, *pickaxe, *hoe, *wheat, *bread;
    int *food[10]; bool creative; const char **names; const int (*rgb)[3];
    const float *pos; float yaw; char *msg; bool *open; int *hand, *handPick, *gear;
};
// cute extras. Tools are made once, treats are made one at a time and stack up
const int TREAT = 17; // item number of the first treat (see items.h)
const int ROCKET_HAND = 25; // firework rocket, free to use
struct Treat { int food, wheat, apple, leaf; const char *cost; };
static const Treat treats[8] = {{4,1,0,0,"1 Wheat"}, {7,2,0,0,"2 Wheat"}, {5,0,0,2,"2 Leaves"}, {7,2,0,0,"2 Wheat"},
                                {7,1,1,0,"1 Wheat, 1 Apple"}, {10,3,0,0,"3 Wheat, 1 Milk"}, {4,1,0,0,"1 Wheat"}, {5,0,1,0,"1 Apple"}};
static int invTab = 0, invPage = 0;
static int craftPage = 0; // the Crafting tab has seven pages
static const char *invTabs[8] = {"Blocks", "Tools", "Furniture", "Food", "Mobs", "Crafting", "Search", "Cute items"};
static char invQuery[24] = "";
static bool invAskSearch = false;
// the keyboard must open between frames, so world.h calls this after drawing
static bool invKeyboard() {
    if (!invAskSearch) return false;
    invAskSearch = false;
    SwkbdState kb;
    swkbdInit(&kb, SWKBD_TYPE_NORMAL, 2, sizeof(invQuery) - 1);
    swkbdSetHintText(&kb, "Search items (leave empty for all)");
    swkbdSetInitialText(&kb, invQuery);
    char typed[sizeof(invQuery)] = "";
    if (swkbdInputText(&kb, typed, sizeof(typed)) == SWKBD_BUTTON_RIGHT) { strcpy(invQuery, typed); invPage = 0; }
    return true;
}
// true if query is somewhere in name, ignoring capitals
static bool matches(const char *name, const char *query) {
    for (;; name++) {
        int i = 0;
        while (query[i] && tolower((unsigned char)name[i]) == tolower((unsigned char)query[i])) i++;
        if (!query[i]) return true;
        if (!*name) return false;
    }
}
static const char *foodNames[10] = {"Cooked fish", "Bread", "Baked potato", "Baked apple", "Apple", "Cabbage", "Tomato", "Carrot", "Potato", "Raw fish"};
static const int foodValue[10] = {8, 5, 8, 8, 4, 4, 3, 3, 0, 0};
static const char *invNote = ""; // name of the last thing tapped

// 8x8 item pictures: 1 = main color, 2 = brown
enum { I_SWORD, I_PICK, I_HOE, I_STICK, I_FISH, I_BREAD, I_ROUND, I_CARROT, I_FACE };
static const char *iconArt[9] = {
    "......11.....111....111....111..2.111....211.....22....22.2.....",
    "..1111.......111.....2111...2.11..2...11.2.....1................",
    "...111.......111.....2.......2.......2.....2.......2............",
    "......22.....222....222....222....222....222....222.....22......",
    "..........111...1.1111.11111211111111111.1111.1...111...........",
    "..........1111...121211.1111111111111111.111111.................",
    "....2......2.....111111.11111111111111111111111..111111...1111..",
    "......22.....22....1112...1111...1111...1111....111.....1.......",
    "11111111111111111221122112211221111111111112211111222211112..211"};
static bool placeable(int t) { return (t >= GRASS && t <= MICROWAVE && t != WATER) || t == DOOR || t == CHEST || (t >= PLANKP && t != GAP && t != PORTALID); }
static void summon(int i, const float *pos, float yaw) {
    Pet &p = pets[i];
    if (!p.count && i >= PET_TYPES) loadCritterPet(p, i - PET_TYPES);
    if (!p.count) return;
    if (p.bad) { p.hidden = false; p.hp = 16; p.cool = 2; } // back again after being defeated
    const float far[4] = {3, 2, 4, 1.5f};
    for (float d : far)
        for (int up = 0; up < 3; up++) {
            float x = pos[0] + sinf(yaw) * d, y = pos[1] + up, z = pos[2] + cosf(yaw) * d;
            if (!blocked(x, y, z)) { p.x = x; p.y = y; p.z = z; p.vy = 0; p.wait = 1; return; }
        }
    p.x = pos[0]; p.y = pos[1]; p.z = pos[2];
}
// down = tapped this frame at (tx, ty). draws too, so call it while drawing the bottom screen
static u32 shade(const int *c, int k) { return C2D_Color32(c[0] * k / 100, c[1] * k / 100, c[2] * k / 100, 255); }
static void quad(float ax, float ay, float bx, float by, float cx, float cy, float dx, float dy, u32 c) {
    C2D_DrawTriangle(ax, ay, c, bx, by, c, cx, cy, c, 0);
    C2D_DrawTriangle(ax, ay, c, cx, cy, c, dx, dy, c, 0);
}
static void cube(float x, float y, const int *c) { // 24 x 26
    quad(x + 12, y, x + 24, y + 6, x + 12, y + 12, x, y + 6, shade(c, 100));
    quad(x, y + 6, x + 12, y + 12, x + 12, y + 26, x, y + 20, shade(c, 75));
    quad(x + 12, y + 12, x + 24, y + 6, x + 24, y + 20, x + 12, y + 26, shade(c, 55));
    for (int i = 0; i < 3; i++) {
        C2D_DrawRectSolid(x + 3 + i * 3, y + 10 + (i * 5) % 9, 0, 2, 2, shade(c, 60));
        C2D_DrawRectSolid(x + 14 + i * 3, y + 17 - (i * 5) % 7, 0, 2, 2, shade(c, 70));
        C2D_DrawRectSolid(x + 6 + i * 5, y + 5 + (i & 1) * 2, 0, 2, 2, shade(c, 85));
    }
}
static void icon(float x, float y, int id, u32 color, float px) {
    for (int i = 0; i < 64; i++) {
        char c = iconArt[id][i];
        if (c != '.') C2D_DrawRectSolid(x + (i % 8) * px, y + (i / 8) * px, 0, px, px, c == '1' ? color : C2D_Color32(105, 70, 40, 255));
    }
}
// down = tapped this frame at (tx, ty). draws too, so call it while drawing the bottom screen
// 8 x 8 like the food pictures. 1 main color, 2 second, 3 extra, k black
static const char *mobArt[15][8] = {
 {"........",".111111.","11111111","1k1111k1","11111111","111kk111","11111111",".111111."}, // 0 slime
 {"..1111..","..k11k..","..1111..",".222222.","12222221","..2222..","..3..3..","..3..3.."}, // 1 person
 {".1....1.",".111111.","11111111","1k1111k1","11222211","112k2k11",".122221.","..1111.."}, // 2 pig
 {"..3333..",".333333.","33111133","31k11k13","33111133",".332233.","..3333..","........"}, // 3 sheep
 {"3......3",".311113.","11111111","1k1111k1",".111111.",".222222.",".2k22k2.","..2222.."}, // 4 cow
 {"...33...","..1111..",".1k11k1.",".112211.","11123111","11111111",".111111.","..2..2.."}, // 5 bird
 {"........","..222..2",".1111.22","1k111222","11111222",".1111.22","..222..2","........"}, // 6 fish
 {"1......1","12....21","11111111","1k1111k1","11111111","112kk211",".122221.","..1111.."}, // 7 cat, fox
 {".2....2.",".1....1.",".111111.",".k1111k.",".111111.","..2222..","..2k2k..","..2222.."}, // 8 horse
 {".11..11.",".k1..1k.","11111111","11111111","1kkkkkk1","12222221",".111111.","11....11"}, // 9 frog
 {"........","2......2","22.11.22","222kk222","22111122","2..11..2","...33...","........"}, // 10 flyer
 {"........","..2222..",".232232.","22222211","2222221k","33333311",".1....1.","........"}, // 11 turtle
 {"..1111..",".111111.","11111111","1k1111k1","11111111",".111111.",".1.11.1.","1..11..1"}, // 12 squid
 {"........","3..11..3",".3k11k3.","33111133","..2222..","33222233",".3....3.","3......3"}, // 13 spider
 {"..1111..",".11..11.",".....11.","....11..","...11...","...11...","........","...11..."}, // 14 no picture
};
struct MobLook { u8 art; u32 c1, c2, c3; }; // colors as 0xRRGGBB
static void mobIcon(int type, float x, float y) {
    static const MobLook look[KINDS] = {
        {0,0x66C85A,0,0}, {1,0x7FA876,0x8A3F48,0x55443A}, {13,0x55455A,0x3A3040,0x2A2230}, {1,0xE4E4D4,0xC4C4B4,0xD8D8C8},
        {2,0xF5A8B0,0xE07C8C,0}, {3,0xF0C8AC,0xE89098,0xF6F4EA}, {4,0x7A4C32,0xD9B49C,0xEDE6DA}, {5,0xF8F8F4,0xF5A623,0xD83030},
        {6,0xF58220,0xF0651A,0}, {6,0x3A8AE8,0xF5CE30,0}, {7,0xF8AAC4,0xE66C9A,0},
        {7,0xB07064,0xD0968C,0}, {8,0xD6A458,0xEBCB8E,0}, {7,0x8A6446,0xF0E4D4,0}, {7,0xF0C658,0xFFF0C8,0}, {8,0x857060,0xD8CCBC,0},
        {8,0xEDEDE8,0xC8BCB4,0}, {8,0x5C3824,0x9A7458,0}, {8,0xDEDED0,0xB0B0A4,0}, {9,0xD8843C,0xF2C080,0}, {4,0xF8DCE4,0xF4A8C0,0xE86898},
        {5,0xE03030,0x404040,0x2A5AD8}, {7,0x96785C,0xF4EEE4,0}, {11,0x88C860,0x3A8A40,0x285C2C}, {1,0xF8F8F4,0x2A2830,0xF0F0EC},
        {11,0xE0B848,0xA04838,0x4A8A3A}, {7,0xC84A40,0xF59038,0}, {1,0xE0AC88,0x96683E,0x5C4636}, {1,0xE0AC88,0x327880,0x4A4050},
        {10,0x4A3830,0x2E2422,0x9A7468}, {10,0xF4ECE0,0xBCA0F0,0xF8D880}, {6,0xA8825A,0x7C6044,0}, {6,0xA83C3C,0x48684C,0},
        {6,0xF0CC48,0x9A702C,0}, {6,0x6A4A34,0x4A3428,0}, {12,0x36507A,0x5474A0,0}, {12,0x28A8A8,0x90F8E0,0},
        {14,0xC8C8C8,0,0}, {14,0xC8C8C8,0,0}, {7,0xE17828,0xF5F0E6,0},
        {10,0x2A2420,0xE8EEF5,0xF0C328}, {7,0xF0F0EB,0x1E1C20,0}, {6,0x8296AA,0x69809A,0}, {8,0xC8AA82,0xAF9169,0}, {4,0xE1DCD0,0xBEB4A5,0x78644B}, {12,0xA5373C,0x782830,0},
        {10,0x5AC8F0,0xBEEBFF,0x1E2846}, {11,0x508C3C,0xA0372D,0xEBC85A}, {4,0xBE282D,0xDCBEB9,0xEBE1BE}};
    const MobLook &m = look[type];
    const char *const *a = mobArt[m.art];
    for (int pass = 0; pass < 2; pass++) // dark outline first, then the colors
        for (int r = 0; r < 8; r++)
            for (int c = 0; c < 8; c++) {
                const char ch = a[r][c];
                if (ch == '.') continue;
                u32 rgb = 0x1C141C;
                if (pass && ch != 'k') {
                    rgb = ch == '1' ? m.c1 : ch == '2' ? m.c2 : m.c3;
                    const bool lit = !r || a[r - 1][c] == '.', dim = r == 7 || c == 7 || a[r + 1][c] == '.' || a[r][c + 1] == '.';
                    u32 out = 0; // bright on top, darker underneath and on the right
                    for (int sh = 16; sh >= 0; sh -= 8) {
                        const int v = ((rgb >> sh) & 255) * (lit ? 120 : dim ? 72 : 100) / 100 + (lit ? 20 : 0);
                        out |= (u32)(v > 255 ? 255 : v) << sh;
                    }
                    rgb = out;
                }
                const int grow = pass ? 0 : 1;
                C2D_DrawRectSolid(x + c * 3 - grow, y + 1 + r * 3 - grow, 0, 3 + grow * 2, 3 + grow * 2,
                                  C2D_Color32((rgb >> 16) & 255, (rgb >> 8) & 255, rgb & 255, 255));
                if (pass && ch == 'k' && r < 5) C2D_DrawRectSolid(x + c * 3, y + 1 + r * 3, 0, 1, 1, C2D_Color32(255, 255, 255, 255)); // a shine in the eye
            }
}
// a 3D picture like the block icons, made from the mob's own boxes: 24 x 24 RGBA
static bool mobRender3D(int type, u8 *out, const MobBox *own = nullptr, int ownCount = 0) {
    static const MobBox slime[3] = {{-.4f,0,-.4f,.4f,.7f,.4f, 100,200,90}, {-.24f,.36f,.4f,-.1f,.52f,.42f, 25,25,25}, {.1f,.36f,.4f,.24f,.52f,.42f, 25,25,25}};
    // two get a symbol of our own instead: a bomb (it blows up) and a shield (it guards)
    static const MobBox bomb[6] = {{-.4f,0,-.4f,.4f,.72f,.4f, 62,62,76}, {-.24f,.72f,-.24f,.24f,.84f,.24f, 120,120,132},
        {-.05f,.84f,-.05f,.05f,1.02f,.05f, 190,150,100}, {-.1f,1.02f,-.1f,.1f,1.2f,.1f, 255,170,40},
        {-.3f,.46f,.4f,-.14f,.62f,.41f, 235,235,245}, {-.3f,.3f,.4f,-.22f,.38f,.41f, 235,235,245}};
    static const MobBox shield[7] = {{-.45f,.45f,0,.45f,1.05f,.14f, 170,178,190}, {-.34f,.25f,0,.34f,.45f,.14f, 170,178,190},
        {-.18f,.08f,0,.18f,.25f,.14f, 170,178,190}, {-.34f,.5f,.14f,.34f,.95f,.17f, 70,120,200},
        {-.08f,.36f,.17f,.08f,.86f,.2f, 250,215,80}, {-.24f,.62f,.17f,.24f,.76f,.2f, 250,215,80}, {-.45f,1.05f,0,.45f,1.12f,.14f, 250,215,80}};
    const MobBox *box = own ? own : type == SLIME ? slime : type == CREEPER ? bomb : type == IRONGOLEM ? shield : models[type].box;
    const int n = own ? ownCount : type == SLIME ? 3 : type == CREEPER ? 6 : type == IRONGOLEM ? 7 : models[type].n;
    if (!n) return false;
    const float d[3] = {-0.62f, -0.44f, -0.65f}, rt[3] = {0.724f, 0, -0.690f}, up[3] = {-0.304f, 0.898f, -0.319f};
    float a0 = 99, a1 = -99, b0 = 99, b1 = -99;
    for (int i = 0; i < n; i++)
        for (int c = 0; c < 8; c++) {
            const float p[3] = {c & 1 ? box[i].x1 : box[i].x0, c & 2 ? box[i].y1 : box[i].y0, c & 4 ? box[i].z1 : box[i].z0};
            const float a = p[0] * rt[0] + p[2] * rt[2], b = p[0] * up[0] + p[1] * up[1] + p[2] * up[2];
            a0 = fminf(a0, a), a1 = fmaxf(a1, a), b0 = fminf(b0, b), b1 = fmaxf(b1, b);
        }
    const float step = fmaxf(a1 - a0, b1 - b0) / 22;
    memset(out, 0, 24 * 24 * 4);
    for (int j = 0; j < 24; j++)
        for (int i = 0; i < 24; i++) {
            const float a = (a0 + a1) / 2 + (i - 11.5f) * step, b = (b0 + b1) / 2 - (j - 11.5f) * step;
            float best = 1e9f;
            for (int k = 0; k < n; k++) {
                const float lo[3] = {box[k].x0, box[k].y0, box[k].z0}, hi[3] = {box[k].x1, box[k].y1, box[k].z1};
                float in = -1e9f, far = 1e9f;
                int side = 0;
                for (int x = 0; x < 3; x++) { // where the line of sight enters this box
                    const float from = rt[x] * a + up[x] * b - d[x] * 10;
                    const float t0 = (hi[x] - from) / d[x], t1 = (lo[x] - from) / d[x]; // d is negative
                    if (t0 > in) in = t0, side = x;
                    far = fminf(far, t1);
                }
                if (in > far || in >= best) continue;
                best = in;
                const int light = side == 1 ? 118 : side == 2 ? 96 : 68; // top, front, side
                const u8 rgb[3] = {box[k].r, box[k].g, box[k].b};
                u8 *o = out + (j * 24 + i) * 4;
                for (int c = 0; c < 3; c++) o[c] = rgb[c] * light / 100 > 255 ? 255 : rgb[c] * light / 100;
                o[3] = 255;
            }
        }
    for (int j = 0; j < 24; j++) // dark outline around the shape
        for (int i = 0; i < 24; i++) {
            u8 *o = out + (j * 24 + i) * 4;
            if (o[3]) continue;
            if ((i && o[-1] == 255) || (i < 23 && o[7] == 255) || (j && o[-93] == 255) || (j < 23 && o[99] == 255))
                o[0] = 28, o[1] = 20, o[2] = 28, o[3] = 254;
        }
    return true;
}
// your own picture for a mob: sdmc:/3ds/BlockWorld3D/mobs/<name>.png (24 x 24 is best, see-through background)
// budget: how many new pictures may still be made this frame, so opening the tab never stalls
static bool myMobIcon(int type, float x, float y, int &budget) {
    static C3D_Tex tex[KINDS];
    static u8 state[KINDS]; // 0 not looked for yet, 1 found, 2 none
    static const Tex3DS_SubTexture part = {24, 24, 0.0f, 1.0f, 24 / 32.0f, 1.0f - 24 / 32.0f};
    static bool scanned = false, mine[KINDS]; // which mobs have your own PNG
    if (!scanned) { // look at the SD card once, not once for every mob
        scanned = true;
        mkdir("sdmc:/3ds/BlockWorld3D/mobs", 0777);
        if (DIR *dir = opendir("sdmc:/3ds/BlockWorld3D/mobs")) {
            while (dirent *e = readdir(dir))
                for (int i = 0; i < KINDS; i++) {
                    char file[48];
                    snprintf(file, sizeof(file), "%s.png", mobNames[i]);
                    if (!strcasecmp(e->d_name, file)) mine[i] = true;
                }
            closedir(dir);
        }
    }
    if (!state[type]) {
        if (budget <= 0) return false; // the flat picture shows until its turn
        budget--;
        state[type] = 2;
        char path[96];
        snprintf(path, sizeof(path), "sdmc:/3ds/BlockWorld3D/mobs/%s.png", mobNames[type]);
        u8 made[24 * 24 * 4];
        u8 *rgba = nullptr;
        int w = 24, h = 24;
        png_image img;
        memset(&img, 0, sizeof(img));
        img.version = PNG_IMAGE_VERSION;
        if (mine[type] && png_image_begin_read_from_file(&img, path)) { // your own drawing wins
            img.format = PNG_FORMAT_RGBA;
            rgba = img.width <= 512 && img.height <= 512 ? (u8 *)malloc(PNG_IMAGE_SIZE(img)) : nullptr;
            if (rgba && png_image_finish_read(&img, nullptr, rgba, 0, nullptr)) w = img.width, h = img.height;
            else { free(rgba); rgba = nullptr; }
            png_image_free(&img);
        }
        const u8 *src = rgba ? rgba : mobRender3D(type, made) ? made : nullptr;
        if (src && C3D_TexInit(&tex[type], 32, 32, GPU_RGBA8)) {
            u32 *out = (u32 *)tex[type].data;
            memset(out, 0, 32 * 32 * 4);
            for (int j = 0; j < 24; j++)
                for (int i = 0; i < 24; i++) {
                    const u8 *px = src + ((j * h / 24) * w + i * w / 24) * 4;
                    int m = 0; // the 3DS keeps pictures in little 8 x 8 tiles
                    for (int bit = 0; bit < 3; bit++) m |= ((i >> bit & 1) << (2 * bit)) | ((j >> bit & 1) << (2 * bit + 1));
                    out[((j >> 3) * 4 + (i >> 3)) * 64 + m] = (u32)px[0] << 24 | (u32)px[1] << 16 | (u32)px[2] << 8 | px[3];
                }
            C3D_TexFlush(&tex[type]);
            C3D_TexSetFilter(&tex[type], GPU_NEAREST, GPU_NEAREST);
            state[type] = 1;
        }
        free(rgba);
    }
    if (state[type] != 1) return false;
    const C2D_Image image = {&tex[type], &part};
    C2D_DrawImageAt(image, x, y, 0);
    return true;
}
// critters get the same 24 x 24 pixel icon as the other mobs, outline and all
static bool critterIcon(int id, float x, float y, int &budget) {
    static C3D_Tex tex[CRITTERS];
    static bool made[CRITTERS];
    static const Tex3DS_SubTexture part = {24, 24, 0.0f, 1.0f, 24 / 32.0f, 1.0f - 24 / 32.0f};
    if (!made[id]) {
        if (budget <= 0) return false; // its turn comes next frame
        budget--;
        MobBox box[32];
        int n = 0;
        for (const Part &p : critterParts[id]) {
            if (p.b[3] <= p.b[0]) continue;
            const u8 *c = critterPal[p.c];
            box[n++] = {p.b[0], p.b[1], p.b[2], p.b[3], p.b[4], p.b[5], c[0], c[1], c[2]};
        }
        u8 rgba[24 * 24 * 4];
        if (!mobRender3D(0, rgba, box, n) || !C3D_TexInit(&tex[id], 32, 32, GPU_RGBA8)) return false;
        u32 *out = (u32 *)tex[id].data;
        memset(out, 0, 32 * 32 * 4);
        for (int j = 0; j < 24; j++)
            for (int i = 0; i < 24; i++) {
                const u8 *px = rgba + (j * 24 + i) * 4;
                int m = 0; // little 8 x 8 tiles
                for (int bit = 0; bit < 3; bit++) m |= ((i >> bit & 1) << (2 * bit)) | ((j >> bit & 1) << (2 * bit + 1));
                out[((j >> 3) * 4 + (i >> 3)) * 64 + m] = (u32)px[0] << 24 | (u32)px[1] << 16 | (u32)px[2] << 8 | px[3];
            }
        C3D_TexFlush(&tex[id]);
        C3D_TexSetFilter(&tex[id], GPU_NEAREST, GPU_NEAREST);
        made[id] = true;
    }
    const C2D_Image image = {&tex[id], &part};
    C2D_DrawImageAt(image, x, y, 0);
    return true;
}
// puts a wild mob a few steps in front of you
static bool summonWild(int type, const float *pos, float yaw) {
    const float x = pos[0] + sinf(yaw) * 3, z = pos[2] + cosf(yaw) * 3;
    for (int up = 0; up < 3; up++) {
        const float y = pos[1] + up + 0.05f;
        if (blocked(x, y, z)) continue;
        for (int i = 0; i < MAXMOB; i++)
            if (!mobs[i].alive) {
                mobs[i] = {true, type, x, y, z, 0, yaw + 3.1416f, 1, 0, mobHp[type]};
                return true;
            }
    }
    return false;
}
// side tab pictures, 12 x 12 drawn at double size. Letters pick a color from tabColor()
static const char *tabArt[8][12] = {
 {"............",".kkkkkkkkkk.",".kGGGGGGGGk.",".kGgGGGgGGk.",".kgggggggGk.",".kgbgggbggk.",".kbbbgbbbgk.",".kbBbbbbbbk.",".kbbbbbBbbk.",".kbbBbbbbbk.",".kkkkkkkkkk.","............"}, // blocks
 {".........kkk","........kcwk",".......kcwck","......kcwck.",".....kcwck..","..k.kcwck...","..kkcwck....","...kcck.....","...kbkk.....","..kbk.kk....","kbbk........","kkk........."}, // sword
 {"............","............","k...........","kk..........","kwwkrrrrrrkk","kwwkrrrrrrrk","kRRRRRRRRRRk","kbbbbbbbbbbk","kkkkkkkkkkkk","kbk......kbk","kkk......kkk","............"}, // bed
 {"......kk....",".....kGk....","..kk.kk.kk..",".krrkkkrrrk.","krwrrrrrrrrk","krwrrrrrrrrk","krrrrrrrrrrk","krrrrrrrrRrk","krrrrrrrRRrk",".krrrrrRRrk.","..krrkkrrk..","...kk..kk..."}, // apple
 {".k........k.","kwk......kwk","kwpk....kpwk","kwwwkkkkwwwk","kwwwwwwwwwwk","kwwwwwwwwwwk","kwkkwwwwkkwk","kwkkwwwwkkwk","kppwwppwwppk","kwwwwkkwwwwk",".kwwwwwwwwk.","..kkkkkkkk.."}, // cat
 {"kkkkkkkkkkkk","kyyykyykyyyk","kyyykyykyyyk","kkkkkkkkkkkk","kbbbbbbbbbbk","kbkkkbbkkkbk","kbkcbbbbckbk","kbbcbbbccbbk","kbbBbbbbBbbk","kbbBbbbbBbbk","kbbbbbbbbbbk","kkkkkkkkkkkk"}, // crafting table
 {"...kkkk.....","..kcccck....",".kcwwccck...","kcwcccccck..","kcwcccccck..","kcccccccck..",".kcccccck...","..kcccckkk..","...kkkk.kbk.",".........kbk","..........kk","............"}, // search
 {"............","..kk....kk..",".krrk..krrk.","krwrrkkrrrrk","krwrrrrrrrrk","krrrrrrrrrRk",".krrrrrrrRk.","..krrrrrRk..","...krrrRk...","....krRk....",".....kk.....","............"}, // cute
};
static u32 tabColor(char c) {
    switch (c) {
        case 'w': return C2D_Color32(255, 255, 255, 255);
        case 'r': return C2D_Color32(232, 72, 96, 255);
        case 'R': return C2D_Color32(176, 44, 76, 255);
        case 'g': return C2D_Color32(76, 160, 60, 255);
        case 'G': return C2D_Color32(130, 210, 80, 255);
        case 'b': return C2D_Color32(160, 104, 60, 255);
        case 'B': return C2D_Color32(112, 70, 44, 255);
        case 'y': return C2D_Color32(232, 184, 112, 255);
        case 'c': return C2D_Color32(110, 210, 232, 255);
        case 'p': return C2D_Color32(248, 150, 180, 255);
        default:  return C2D_Color32(58, 36, 44, 255); // k, the outline
    }
}
static void invMenu(Inv &v, C2D_TextBuf tb, bool down, int tx, int ty) {
    // cottagecore: wood, leaf green and cream
    // cream and mauve, with little vines
    const u32 panel = C2D_Color32(244, 232, 218, 255), slot = C2D_Color32(184, 156, 148, 255),
              edge = C2D_Color32(246, 232, 214, 255), tabCol = C2D_Color32(184, 156, 148, 255),
              dark = C2D_Color32(96, 66, 62, 255), white = C2D_Color32(255, 255, 255, 255), cream = C2D_Color32(255, 250, 240, 255),
              steel = C2D_Color32(130, 205, 195, 255), red = C2D_Color32(240, 120, 145, 255),
              green = C2D_Color32(150, 200, 130, 255);
    auto text = [&](const char *s, float x, float y, float size, u32 c) {
        C2D_Text t;
        C2D_TextBufClear(tb);
        C2D_TextParse(&t, tb, s);
        C2D_DrawText(&t, C2D_WithColor, x, y, 0, size, size, c);
    };
    auto rect = [](float x, float y, float w, float h, u32 c) { C2D_DrawRectSolid(x, y, 0, w, h, c); };
    auto soft = [&](float x, float y, float w, float h, u32 c) { // rounded corners
        rect(x + 3, y, w - 6, h, c);
        rect(x + 1, y + 1, w - 2, h - 2, c);
        rect(x, y + 3, w, h - 6, c);
    };
    auto heart = [&](float x, float y, u32 c) {
        rect(x, y, 4, 4, c); rect(x + 6, y, 4, 4, c);
        rect(x, y + 2, 10, 4, c); rect(x + 2, y + 6, 6, 2, c); rect(x + 4, y + 8, 2, 2, c);
    };
    auto hitBox = [&](int x, int y, int w, int h) { return down && tx >= x && tx < x + w && ty >= y && ty < y + h; };
    const int wood[3] = {170, 132, 80}, brick[3] = {170, 80, 60};
    rect(36, 40, 284, 200, panel);
    rect(36, 0, 142, 40, panel);
    rect(42, 44, 270, 182, C2D_Color32(202, 176, 166, 255));
    auto tabY = [](int i) { return i * 30; }; // tabs down the left side
    for (int i = 0; i < 8; i++) {
        if (hitBox(0, tabY(i), 36, 30)) {
            invPage = invTab == i ? invPage + 1 : 0; // tap a tab again for the next page
            invTab = i;
            invNote = "";
            down = false;
        }
    }
    static const short vines[][7] = {
                {39, 40, 4, 1, 140, 160, 90}, {40, 38, 2, 2, 118, 142, 70}, {39, 234, 4, 1, 140, 160, 90}, {40, 232, 2, 2, 118, 142, 70},
                {43, 40, 4, 1, 140, 160, 90}, {44, 41, 2, 2, 118, 142, 70}, {43, 234, 4, 1, 140, 160, 90}, {44, 235, 2, 2, 118, 142, 70},
                {47, 40, 4, 1, 140, 160, 90}, {48, 38, 2, 2, 118, 142, 70}, {47, 234, 4, 1, 140, 160, 90}, {48, 232, 2, 2, 118, 142, 70},
                {48, 233, 2, 3, 186, 140, 190}, {51, 40, 4, 1, 140, 160, 90}, {52, 41, 2, 2, 118, 142, 70}, {52, 39, 2, 3, 186, 140, 190},
                {51, 234, 4, 1, 140, 160, 90}, {52, 235, 2, 2, 118, 142, 70}, {55, 40, 4, 1, 140, 160, 90}, {56, 38, 2, 2, 118, 142, 70},
                {55, 234, 4, 1, 140, 160, 90}, {56, 232, 2, 2, 118, 142, 70}, {59, 40, 4, 1, 140, 160, 90}, {60, 38, 2, 2, 118, 142, 70},
                {59, 234, 4, 1, 140, 160, 90}, {60, 232, 2, 2, 118, 142, 70}, {60, 233, 2, 3, 186, 140, 190}, {63, 40, 4, 1, 140, 160, 90},
                {64, 41, 2, 2, 118, 142, 70}, {64, 39, 2, 3, 186, 140, 190}, {63, 234, 4, 1, 140, 160, 90}, {64, 235, 2, 2, 118, 142, 70},
                {67, 40, 4, 1, 140, 160, 90}, {68, 41, 2, 2, 118, 142, 70}, {67, 234, 4, 1, 140, 160, 90}, {68, 235, 2, 2, 118, 142, 70},
                {71, 40, 4, 1, 140, 160, 90}, {72, 41, 2, 2, 118, 142, 70}, {71, 234, 4, 1, 140, 160, 90}, {72, 235, 2, 2, 118, 142, 70},
                {75, 40, 4, 1, 140, 160, 90}, {76, 41, 2, 2, 118, 142, 70}, {75, 234, 4, 1, 140, 160, 90}, {76, 232, 2, 2, 118, 142, 70},
                {79, 40, 4, 1, 140, 160, 90}, {80, 41, 2, 2, 118, 142, 70}, {79, 234, 4, 1, 140, 160, 90}, {80, 232, 2, 2, 118, 142, 70},
                {83, 40, 4, 1, 140, 160, 90}, {84, 38, 2, 2, 118, 142, 70}, {83, 234, 4, 1, 140, 160, 90}, {84, 232, 2, 2, 118, 142, 70},
                {84, 233, 2, 3, 186, 140, 190}, {87, 40, 4, 1, 140, 160, 90}, {88, 38, 2, 2, 118, 142, 70}, {87, 234, 4, 1, 140, 160, 90},
                {88, 232, 2, 2, 118, 142, 70}, {88, 233, 2, 3, 186, 140, 190}, {91, 40, 4, 1, 140, 160, 90}, {92, 38, 2, 2, 118, 142, 70},
                {92, 39, 2, 3, 186, 140, 190}, {91, 234, 4, 1, 140, 160, 90}, {92, 232, 2, 2, 118, 142, 70}, {95, 40, 4, 1, 140, 160, 90},
                {96, 41, 2, 2, 118, 142, 70}, {95, 234, 4, 1, 140, 160, 90}, {96, 235, 2, 2, 118, 142, 70}, {96, 233, 2, 3, 186, 140, 190},
                {99, 40, 4, 1, 140, 160, 90}, {100, 41, 2, 2, 118, 142, 70}, {99, 234, 4, 1, 140, 160, 90}, {100, 232, 2, 2, 118, 142, 70},
                {103, 40, 4, 1, 140, 160, 90}, {104, 41, 2, 2, 118, 142, 70}, {103, 234, 4, 1, 140, 160, 90}, {104, 235, 2, 2, 118, 142, 70},
                {107, 40, 4, 1, 140, 160, 90}, {108, 41, 2, 2, 118, 142, 70}, {107, 234, 4, 1, 140, 160, 90}, {108, 235, 2, 2, 118, 142, 70},
                {111, 40, 4, 1, 140, 160, 90}, {112, 41, 2, 2, 118, 142, 70}, {111, 234, 4, 1, 140, 160, 90}, {112, 232, 2, 2, 118, 142, 70},
                {115, 40, 4, 1, 140, 160, 90}, {116, 38, 2, 2, 118, 142, 70}, {115, 234, 4, 1, 140, 160, 90}, {116, 235, 2, 2, 118, 142, 70},
                {119, 40, 4, 1, 140, 160, 90}, {120, 38, 2, 2, 118, 142, 70}, {119, 234, 4, 1, 140, 160, 90}, {120, 235, 2, 2, 118, 142, 70},
                {123, 40, 4, 1, 140, 160, 90}, {124, 41, 2, 2, 118, 142, 70}, {123, 234, 4, 1, 140, 160, 90}, {124, 232, 2, 2, 118, 142, 70},
                {127, 40, 4, 1, 140, 160, 90}, {128, 41, 2, 2, 118, 142, 70}, {127, 234, 4, 1, 140, 160, 90}, {128, 232, 2, 2, 118, 142, 70},
                {128, 233, 2, 3, 186, 140, 190}, {131, 40, 4, 1, 140, 160, 90}, {132, 41, 2, 2, 118, 142, 70}, {131, 234, 4, 1, 140, 160, 90},
                {132, 235, 2, 2, 118, 142, 70}, {132, 233, 2, 3, 186, 140, 190}, {135, 40, 4, 1, 140, 160, 90}, {136, 41, 2, 2, 118, 142, 70},
                {135, 234, 4, 1, 140, 160, 90}, {136, 232, 2, 2, 118, 142, 70}, {139, 40, 4, 1, 140, 160, 90}, {140, 38, 2, 2, 118, 142, 70},
                {140, 39, 2, 3, 186, 140, 190}, {139, 234, 4, 1, 140, 160, 90}, {140, 235, 2, 2, 118, 142, 70}, {143, 40, 4, 1, 140, 160, 90},
                {144, 41, 2, 2, 118, 142, 70}, {143, 234, 4, 1, 140, 160, 90}, {144, 235, 2, 2, 118, 142, 70}, {147, 40, 4, 1, 140, 160, 90},
                {148, 41, 2, 2, 118, 142, 70}, {148, 39, 2, 3, 186, 140, 190}, {147, 234, 4, 1, 140, 160, 90}, {148, 235, 2, 2, 118, 142, 70},
                {151, 40, 4, 1, 140, 160, 90}, {152, 41, 2, 2, 118, 142, 70}, {151, 234, 4, 1, 140, 160, 90}, {152, 232, 2, 2, 118, 142, 70},
                {155, 40, 4, 1, 140, 160, 90}, {156, 38, 2, 2, 118, 142, 70}, {155, 234, 4, 1, 140, 160, 90}, {156, 232, 2, 2, 118, 142, 70},
                {159, 40, 4, 1, 140, 160, 90}, {160, 38, 2, 2, 118, 142, 70}, {160, 39, 2, 3, 186, 140, 190}, {159, 234, 4, 1, 140, 160, 90},
                {160, 232, 2, 2, 118, 142, 70}, {163, 40, 4, 1, 140, 160, 90}, {164, 41, 2, 2, 118, 142, 70}, {163, 234, 4, 1, 140, 160, 90},
                {164, 232, 2, 2, 118, 142, 70}, {164, 233, 2, 3, 186, 140, 190}, {167, 40, 4, 1, 140, 160, 90}, {168, 41, 2, 2, 118, 142, 70},
                {167, 234, 4, 1, 140, 160, 90}, {168, 235, 2, 2, 118, 142, 70}, {171, 40, 4, 1, 140, 160, 90}, {172, 38, 2, 2, 118, 142, 70},
                {171, 234, 4, 1, 140, 160, 90}, {172, 232, 2, 2, 118, 142, 70}, {175, 40, 4, 1, 140, 160, 90}, {176, 41, 2, 2, 118, 142, 70},
                {175, 234, 4, 1, 140, 160, 90}, {176, 232, 2, 2, 118, 142, 70}, {179, 40, 4, 1, 140, 160, 90}, {180, 41, 2, 2, 118, 142, 70},
                {179, 234, 4, 1, 140, 160, 90}, {180, 232, 2, 2, 118, 142, 70}, {183, 40, 4, 1, 140, 160, 90}, {184, 38, 2, 2, 118, 142, 70},
                {183, 234, 4, 1, 140, 160, 90}, {184, 235, 2, 2, 118, 142, 70}, {187, 40, 4, 1, 140, 160, 90}, {188, 41, 2, 2, 118, 142, 70},
                {187, 234, 4, 1, 140, 160, 90}, {188, 232, 2, 2, 118, 142, 70}, {191, 40, 4, 1, 140, 160, 90}, {192, 38, 2, 2, 118, 142, 70},
                {191, 234, 4, 1, 140, 160, 90}, {192, 235, 2, 2, 118, 142, 70}, {195, 40, 4, 1, 140, 160, 90}, {196, 41, 2, 2, 118, 142, 70},
                {195, 234, 4, 1, 140, 160, 90}, {196, 232, 2, 2, 118, 142, 70}, {199, 40, 4, 1, 140, 160, 90}, {200, 38, 2, 2, 118, 142, 70},
                {200, 39, 2, 3, 186, 140, 190}, {199, 234, 4, 1, 140, 160, 90}, {200, 235, 2, 2, 118, 142, 70}, {200, 233, 2, 3, 186, 140, 190},
                {203, 40, 4, 1, 140, 160, 90}, {204, 38, 2, 2, 118, 142, 70}, {203, 234, 4, 1, 140, 160, 90}, {204, 235, 2, 2, 118, 142, 70},
                {207, 40, 4, 1, 140, 160, 90}, {208, 38, 2, 2, 118, 142, 70}, {207, 234, 4, 1, 140, 160, 90}, {208, 235, 2, 2, 118, 142, 70},
                {211, 40, 4, 1, 140, 160, 90}, {212, 38, 2, 2, 118, 142, 70}, {211, 234, 4, 1, 140, 160, 90}, {212, 232, 2, 2, 118, 142, 70},
                {215, 40, 4, 1, 140, 160, 90}, {216, 38, 2, 2, 118, 142, 70}, {216, 39, 2, 3, 186, 140, 190}, {215, 234, 4, 1, 140, 160, 90},
                {216, 232, 2, 2, 118, 142, 70}, {219, 40, 4, 1, 140, 160, 90}, {220, 38, 2, 2, 118, 142, 70}, {219, 234, 4, 1, 140, 160, 90},
                {220, 232, 2, 2, 118, 142, 70}, {220, 233, 2, 3, 186, 140, 190}, {223, 40, 4, 1, 140, 160, 90}, {224, 41, 2, 2, 118, 142, 70},
                {223, 234, 4, 1, 140, 160, 90}, {224, 235, 2, 2, 118, 142, 70}, {227, 40, 4, 1, 140, 160, 90}, {228, 41, 2, 2, 118, 142, 70},
                {227, 234, 4, 1, 140, 160, 90}, {228, 232, 2, 2, 118, 142, 70}, {231, 40, 4, 1, 140, 160, 90}, {232, 41, 2, 2, 118, 142, 70},
                {231, 234, 4, 1, 140, 160, 90}, {232, 232, 2, 2, 118, 142, 70}, {235, 40, 4, 1, 140, 160, 90}, {236, 41, 2, 2, 118, 142, 70},
                {235, 234, 4, 1, 140, 160, 90}, {236, 235, 2, 2, 118, 142, 70}, {239, 40, 4, 1, 140, 160, 90}, {240, 38, 2, 2, 118, 142, 70},
                {239, 234, 4, 1, 140, 160, 90}, {240, 235, 2, 2, 118, 142, 70}, {243, 40, 4, 1, 140, 160, 90}, {244, 38, 2, 2, 118, 142, 70},
                {243, 234, 4, 1, 140, 160, 90}, {244, 232, 2, 2, 118, 142, 70}, {247, 40, 4, 1, 140, 160, 90}, {248, 38, 2, 2, 118, 142, 70},
                {247, 234, 4, 1, 140, 160, 90}, {248, 232, 2, 2, 118, 142, 70}, {251, 40, 4, 1, 140, 160, 90}, {252, 41, 2, 2, 118, 142, 70},
                {251, 234, 4, 1, 140, 160, 90}, {252, 235, 2, 2, 118, 142, 70}, {255, 40, 4, 1, 140, 160, 90}, {256, 38, 2, 2, 118, 142, 70},
                {255, 234, 4, 1, 140, 160, 90}, {256, 232, 2, 2, 118, 142, 70}, {259, 40, 4, 1, 140, 160, 90}, {260, 38, 2, 2, 118, 142, 70},
                {259, 234, 4, 1, 140, 160, 90}, {260, 235, 2, 2, 118, 142, 70}, {263, 40, 4, 1, 140, 160, 90}, {264, 38, 2, 2, 118, 142, 70},
                {263, 234, 4, 1, 140, 160, 90}, {264, 235, 2, 2, 118, 142, 70}, {267, 40, 4, 1, 140, 160, 90}, {268, 41, 2, 2, 118, 142, 70},
                {267, 234, 4, 1, 140, 160, 90}, {268, 232, 2, 2, 118, 142, 70}, {271, 40, 4, 1, 140, 160, 90}, {272, 41, 2, 2, 118, 142, 70},
                {272, 39, 2, 3, 186, 140, 190}, {271, 234, 4, 1, 140, 160, 90}, {272, 232, 2, 2, 118, 142, 70}, {275, 40, 4, 1, 140, 160, 90},
                {276, 38, 2, 2, 118, 142, 70}, {275, 234, 4, 1, 140, 160, 90}, {276, 235, 2, 2, 118, 142, 70}, {279, 40, 4, 1, 140, 160, 90},
                {280, 38, 2, 2, 118, 142, 70}, {279, 234, 4, 1, 140, 160, 90}, {280, 235, 2, 2, 118, 142, 70}, {283, 40, 4, 1, 140, 160, 90},
                {284, 41, 2, 2, 118, 142, 70}, {283, 234, 4, 1, 140, 160, 90}, {284, 235, 2, 2, 118, 142, 70}, {287, 40, 4, 1, 140, 160, 90},
                {288, 38, 2, 2, 118, 142, 70}, {288, 39, 2, 3, 186, 140, 190}, {287, 234, 4, 1, 140, 160, 90}, {288, 235, 2, 2, 118, 142, 70},
                {291, 40, 4, 1, 140, 160, 90}, {292, 38, 2, 2, 118, 142, 70}, {291, 234, 4, 1, 140, 160, 90}, {292, 235, 2, 2, 118, 142, 70},
                {295, 40, 4, 1, 140, 160, 90}, {296, 38, 2, 2, 118, 142, 70}, {295, 234, 4, 1, 140, 160, 90}, {296, 235, 2, 2, 118, 142, 70},
                {299, 40, 4, 1, 140, 160, 90}, {300, 41, 2, 2, 118, 142, 70}, {299, 234, 4, 1, 140, 160, 90}, {300, 232, 2, 2, 118, 142, 70},
                {303, 40, 4, 1, 140, 160, 90}, {304, 41, 2, 2, 118, 142, 70}, {303, 234, 4, 1, 140, 160, 90}, {304, 232, 2, 2, 118, 142, 70},
                {307, 40, 4, 1, 140, 160, 90}, {308, 38, 2, 2, 118, 142, 70}, {307, 234, 4, 1, 140, 160, 90}, {308, 232, 2, 2, 118, 142, 70},
                {311, 40, 4, 1, 140, 160, 90}, {312, 41, 2, 2, 118, 142, 70}, {311, 234, 4, 1, 140, 160, 90}, {312, 232, 2, 2, 118, 142, 70},
                {39, 40, 1, 4, 140, 160, 90}, {40, 41, 2, 2, 118, 142, 70}, {314, 40, 1, 4, 140, 160, 90}, {312, 41, 2, 2, 118, 142, 70},
                {39, 44, 1, 4, 140, 160, 90}, {37, 45, 2, 2, 118, 142, 70}, {314, 44, 1, 4, 140, 160, 90}, {315, 45, 2, 2, 118, 142, 70},
                {39, 48, 1, 4, 140, 160, 90}, {40, 49, 2, 2, 118, 142, 70}, {314, 48, 1, 4, 140, 160, 90}, {315, 49, 2, 2, 118, 142, 70},
                {39, 52, 1, 4, 140, 160, 90}, {40, 53, 2, 2, 118, 142, 70}, {314, 52, 1, 4, 140, 160, 90}, {315, 53, 2, 2, 118, 142, 70},
                {39, 56, 1, 4, 140, 160, 90}, {40, 57, 2, 2, 118, 142, 70}, {314, 56, 1, 4, 140, 160, 90}, {315, 57, 2, 2, 118, 142, 70},
                {39, 60, 1, 4, 140, 160, 90}, {37, 61, 2, 2, 118, 142, 70}, {314, 60, 1, 4, 140, 160, 90}, {312, 61, 2, 2, 118, 142, 70},
                {39, 64, 1, 4, 140, 160, 90}, {40, 65, 2, 2, 118, 142, 70}, {314, 64, 1, 4, 140, 160, 90}, {315, 65, 2, 2, 118, 142, 70},
                {39, 68, 1, 4, 140, 160, 90}, {40, 69, 2, 2, 118, 142, 70}, {314, 68, 1, 4, 140, 160, 90}, {315, 69, 2, 2, 118, 142, 70},
                {315, 67, 2, 3, 186, 140, 190}, {39, 72, 1, 4, 140, 160, 90}, {40, 73, 2, 2, 118, 142, 70}, {314, 72, 1, 4, 140, 160, 90},
                {315, 73, 2, 2, 118, 142, 70}, {39, 76, 1, 4, 140, 160, 90}, {40, 77, 2, 2, 118, 142, 70}, {40, 75, 2, 3, 186, 140, 190},
                {314, 76, 1, 4, 140, 160, 90}, {312, 77, 2, 2, 118, 142, 70}, {39, 80, 1, 4, 140, 160, 90}, {37, 81, 2, 2, 118, 142, 70},
                {40, 79, 2, 3, 186, 140, 190}, {314, 80, 1, 4, 140, 160, 90}, {312, 81, 2, 2, 118, 142, 70}, {315, 79, 2, 3, 186, 140, 190},
                {39, 84, 1, 4, 140, 160, 90}, {37, 85, 2, 2, 118, 142, 70}, {314, 84, 1, 4, 140, 160, 90}, {315, 85, 2, 2, 118, 142, 70},
                {39, 88, 1, 4, 140, 160, 90}, {37, 89, 2, 2, 118, 142, 70}, {314, 88, 1, 4, 140, 160, 90}, {315, 89, 2, 2, 118, 142, 70},
                {39, 92, 1, 4, 140, 160, 90}, {40, 93, 2, 2, 118, 142, 70}, {40, 91, 2, 3, 186, 140, 190}, {314, 92, 1, 4, 140, 160, 90},
                {312, 93, 2, 2, 118, 142, 70}, {39, 96, 1, 4, 140, 160, 90}, {40, 97, 2, 2, 118, 142, 70}, {40, 95, 2, 3, 186, 140, 190},
                {314, 96, 1, 4, 140, 160, 90}, {315, 97, 2, 2, 118, 142, 70}, {39, 100, 1, 4, 140, 160, 90}, {37, 101, 2, 2, 118, 142, 70},
                {314, 100, 1, 4, 140, 160, 90}, {312, 101, 2, 2, 118, 142, 70}, {39, 104, 1, 4, 140, 160, 90}, {37, 105, 2, 2, 118, 142, 70},
                {314, 104, 1, 4, 140, 160, 90}, {315, 105, 2, 2, 118, 142, 70}, {39, 108, 1, 4, 140, 160, 90}, {37, 109, 2, 2, 118, 142, 70},
                {40, 107, 2, 3, 186, 140, 190}, {314, 108, 1, 4, 140, 160, 90}, {312, 109, 2, 2, 118, 142, 70}, {39, 112, 1, 4, 140, 160, 90},
                {37, 113, 2, 2, 118, 142, 70}, {314, 112, 1, 4, 140, 160, 90}, {315, 113, 2, 2, 118, 142, 70}, {39, 116, 1, 4, 140, 160, 90},
                {40, 117, 2, 2, 118, 142, 70}, {314, 116, 1, 4, 140, 160, 90}, {312, 117, 2, 2, 118, 142, 70}, {315, 115, 2, 3, 186, 140, 190},
                {39, 120, 1, 4, 140, 160, 90}, {40, 121, 2, 2, 118, 142, 70}, {314, 120, 1, 4, 140, 160, 90}, {312, 121, 2, 2, 118, 142, 70},
                {39, 124, 1, 4, 140, 160, 90}, {40, 125, 2, 2, 118, 142, 70}, {314, 124, 1, 4, 140, 160, 90}, {315, 125, 2, 2, 118, 142, 70},
                {39, 128, 1, 4, 140, 160, 90}, {40, 129, 2, 2, 118, 142, 70}, {314, 128, 1, 4, 140, 160, 90}, {315, 129, 2, 2, 118, 142, 70},
                {39, 132, 1, 4, 140, 160, 90}, {40, 133, 2, 2, 118, 142, 70}, {40, 131, 2, 3, 186, 140, 190}, {314, 132, 1, 4, 140, 160, 90},
                {312, 133, 2, 2, 118, 142, 70}, {315, 131, 2, 3, 186, 140, 190}, {39, 136, 1, 4, 140, 160, 90}, {37, 137, 2, 2, 118, 142, 70},
                {314, 136, 1, 4, 140, 160, 90}, {312, 137, 2, 2, 118, 142, 70}, {39, 140, 1, 4, 140, 160, 90}, {37, 141, 2, 2, 118, 142, 70},
                {314, 140, 1, 4, 140, 160, 90}, {315, 141, 2, 2, 118, 142, 70}, {39, 144, 1, 4, 140, 160, 90}, {40, 145, 2, 2, 118, 142, 70},
                {314, 144, 1, 4, 140, 160, 90}, {312, 145, 2, 2, 118, 142, 70}, {39, 148, 1, 4, 140, 160, 90}, {37, 149, 2, 2, 118, 142, 70},
                {314, 148, 1, 4, 140, 160, 90}, {315, 149, 2, 2, 118, 142, 70}, {315, 147, 2, 3, 186, 140, 190}, {39, 152, 1, 4, 140, 160, 90},
                {40, 153, 2, 2, 118, 142, 70}, {314, 152, 1, 4, 140, 160, 90}, {312, 153, 2, 2, 118, 142, 70}, {39, 156, 1, 4, 140, 160, 90},
                {37, 157, 2, 2, 118, 142, 70}, {314, 156, 1, 4, 140, 160, 90}, {312, 157, 2, 2, 118, 142, 70}, {315, 155, 2, 3, 186, 140, 190},
                {39, 160, 1, 4, 140, 160, 90}, {37, 161, 2, 2, 118, 142, 70}, {314, 160, 1, 4, 140, 160, 90}, {315, 161, 2, 2, 118, 142, 70},
                {39, 164, 1, 4, 140, 160, 90}, {40, 165, 2, 2, 118, 142, 70}, {314, 164, 1, 4, 140, 160, 90}, {312, 165, 2, 2, 118, 142, 70},
                {315, 163, 2, 3, 186, 140, 190}, {39, 168, 1, 4, 140, 160, 90}, {40, 169, 2, 2, 118, 142, 70}, {40, 167, 2, 3, 186, 140, 190},
                {314, 168, 1, 4, 140, 160, 90}, {312, 169, 2, 2, 118, 142, 70}, {39, 172, 1, 4, 140, 160, 90}, {40, 173, 2, 2, 118, 142, 70},
                {314, 172, 1, 4, 140, 160, 90}, {315, 173, 2, 2, 118, 142, 70}, {315, 171, 2, 3, 186, 140, 190}, {39, 176, 1, 4, 140, 160, 90},
                {37, 177, 2, 2, 118, 142, 70}, {314, 176, 1, 4, 140, 160, 90}, {315, 177, 2, 2, 118, 142, 70}, {39, 180, 1, 4, 140, 160, 90},
                {40, 181, 2, 2, 118, 142, 70}, {314, 180, 1, 4, 140, 160, 90}, {315, 181, 2, 2, 118, 142, 70}, {39, 184, 1, 4, 140, 160, 90},
                {37, 185, 2, 2, 118, 142, 70}, {314, 184, 1, 4, 140, 160, 90}, {312, 185, 2, 2, 118, 142, 70}, {315, 183, 2, 3, 186, 140, 190},
                {39, 188, 1, 4, 140, 160, 90}, {40, 189, 2, 2, 118, 142, 70}, {40, 187, 2, 3, 186, 140, 190}, {314, 188, 1, 4, 140, 160, 90},
                {315, 189, 2, 2, 118, 142, 70}, {39, 192, 1, 4, 140, 160, 90}, {37, 193, 2, 2, 118, 142, 70}, {314, 192, 1, 4, 140, 160, 90},
                {312, 193, 2, 2, 118, 142, 70}, {39, 196, 1, 4, 140, 160, 90}, {37, 197, 2, 2, 118, 142, 70}, {314, 196, 1, 4, 140, 160, 90},
                {315, 197, 2, 2, 118, 142, 70}, {39, 200, 1, 4, 140, 160, 90}, {40, 201, 2, 2, 118, 142, 70}, {314, 200, 1, 4, 140, 160, 90},
                {315, 201, 2, 2, 118, 142, 70}, {39, 204, 1, 4, 140, 160, 90}, {40, 205, 2, 2, 118, 142, 70}, {314, 204, 1, 4, 140, 160, 90},
                {312, 205, 2, 2, 118, 142, 70}, {39, 208, 1, 4, 140, 160, 90}, {40, 209, 2, 2, 118, 142, 70}, {314, 208, 1, 4, 140, 160, 90},
                {312, 209, 2, 2, 118, 142, 70}, {315, 207, 2, 3, 186, 140, 190}, {39, 212, 1, 4, 140, 160, 90}, {40, 213, 2, 2, 118, 142, 70},
                {314, 212, 1, 4, 140, 160, 90}, {312, 213, 2, 2, 118, 142, 70}, {39, 216, 1, 4, 140, 160, 90}, {37, 217, 2, 2, 118, 142, 70},
                {314, 216, 1, 4, 140, 160, 90}, {312, 217, 2, 2, 118, 142, 70}, {39, 220, 1, 4, 140, 160, 90}, {37, 221, 2, 2, 118, 142, 70},
                {314, 220, 1, 4, 140, 160, 90}, {315, 221, 2, 2, 118, 142, 70}, {315, 219, 2, 3, 186, 140, 190}, {39, 224, 1, 4, 140, 160, 90},
                {40, 225, 2, 2, 118, 142, 70}, {40, 223, 2, 3, 186, 140, 190}, {314, 224, 1, 4, 140, 160, 90}, {312, 225, 2, 2, 118, 142, 70},
                {39, 228, 1, 4, 140, 160, 90}, {40, 229, 2, 2, 118, 142, 70}, {40, 227, 2, 3, 186, 140, 190}, {314, 228, 1, 4, 140, 160, 90},
                {312, 229, 2, 2, 118, 142, 70}, {39, 232, 1, 4, 140, 160, 90}, {37, 233, 2, 2, 118, 142, 70}, {40, 231, 2, 3, 186, 140, 190},
                {314, 232, 1, 4, 140, 160, 90}, {315, 233, 2, 2, 118, 142, 70}, {39, 3, 4, 1, 140, 160, 90}, {40, 1, 2, 2, 118, 142, 70},
                {39, 35, 4, 1, 140, 160, 90}, {40, 36, 2, 2, 118, 142, 70}, {43, 3, 4, 1, 140, 160, 90}, {44, 4, 2, 2, 118, 142, 70},
                {43, 35, 4, 1, 140, 160, 90}, {44, 36, 2, 2, 118, 142, 70}, {47, 3, 4, 1, 140, 160, 90}, {48, 4, 2, 2, 118, 142, 70},
                {47, 35, 4, 1, 140, 160, 90}, {48, 33, 2, 2, 118, 142, 70}, {51, 3, 4, 1, 140, 160, 90}, {52, 1, 2, 2, 118, 142, 70},
                {52, 2, 2, 3, 186, 140, 190}, {51, 35, 4, 1, 140, 160, 90}, {52, 33, 2, 2, 118, 142, 70}, {55, 3, 4, 1, 140, 160, 90},
                {56, 1, 2, 2, 118, 142, 70}, {55, 35, 4, 1, 140, 160, 90}, {56, 33, 2, 2, 118, 142, 70}, {59, 3, 4, 1, 140, 160, 90},
                {60, 1, 2, 2, 118, 142, 70}, {59, 35, 4, 1, 140, 160, 90}, {60, 36, 2, 2, 118, 142, 70}, {63, 3, 4, 1, 140, 160, 90},
                {64, 1, 2, 2, 118, 142, 70}, {63, 35, 4, 1, 140, 160, 90}, {64, 36, 2, 2, 118, 142, 70}, {67, 3, 4, 1, 140, 160, 90},
                {68, 1, 2, 2, 118, 142, 70}, {67, 35, 4, 1, 140, 160, 90}, {68, 36, 2, 2, 118, 142, 70}, {71, 3, 4, 1, 140, 160, 90},
                {72, 4, 2, 2, 118, 142, 70}, {71, 35, 4, 1, 140, 160, 90}, {72, 36, 2, 2, 118, 142, 70}, {75, 3, 4, 1, 140, 160, 90},
                {76, 1, 2, 2, 118, 142, 70}, {75, 35, 4, 1, 140, 160, 90}, {76, 36, 2, 2, 118, 142, 70}, {79, 3, 4, 1, 140, 160, 90},
                {80, 4, 2, 2, 118, 142, 70}, {79, 35, 4, 1, 140, 160, 90}, {80, 36, 2, 2, 118, 142, 70}, {83, 3, 4, 1, 140, 160, 90},
                {84, 1, 2, 2, 118, 142, 70}, {83, 35, 4, 1, 140, 160, 90}, {84, 36, 2, 2, 118, 142, 70}, {87, 3, 4, 1, 140, 160, 90},
                {88, 4, 2, 2, 118, 142, 70}, {87, 35, 4, 1, 140, 160, 90}, {88, 36, 2, 2, 118, 142, 70}, {91, 3, 4, 1, 140, 160, 90},
                {92, 1, 2, 2, 118, 142, 70}, {91, 35, 4, 1, 140, 160, 90}, {92, 33, 2, 2, 118, 142, 70}, {95, 3, 4, 1, 140, 160, 90},
                {96, 1, 2, 2, 118, 142, 70}, {95, 35, 4, 1, 140, 160, 90}, {96, 36, 2, 2, 118, 142, 70}, {96, 34, 2, 3, 186, 140, 190},
                {99, 3, 4, 1, 140, 160, 90}, {100, 1, 2, 2, 118, 142, 70}, {99, 35, 4, 1, 140, 160, 90}, {100, 36, 2, 2, 118, 142, 70},
                {103, 3, 4, 1, 140, 160, 90}, {104, 4, 2, 2, 118, 142, 70}, {103, 35, 4, 1, 140, 160, 90}, {104, 36, 2, 2, 118, 142, 70},
                {107, 3, 4, 1, 140, 160, 90}, {108, 1, 2, 2, 118, 142, 70}, {107, 35, 4, 1, 140, 160, 90}, {108, 36, 2, 2, 118, 142, 70},
                {111, 3, 4, 1, 140, 160, 90}, {112, 4, 2, 2, 118, 142, 70}, {111, 35, 4, 1, 140, 160, 90}, {112, 33, 2, 2, 118, 142, 70},
                {112, 34, 2, 3, 186, 140, 190}, {115, 3, 4, 1, 140, 160, 90}, {116, 1, 2, 2, 118, 142, 70}, {115, 35, 4, 1, 140, 160, 90},
                {116, 33, 2, 2, 118, 142, 70}, {119, 3, 4, 1, 140, 160, 90}, {120, 1, 2, 2, 118, 142, 70}, {119, 35, 4, 1, 140, 160, 90},
                {120, 36, 2, 2, 118, 142, 70}, {123, 3, 4, 1, 140, 160, 90}, {124, 4, 2, 2, 118, 142, 70}, {123, 35, 4, 1, 140, 160, 90},
                {124, 36, 2, 2, 118, 142, 70}, {127, 3, 4, 1, 140, 160, 90}, {128, 4, 2, 2, 118, 142, 70}, {127, 35, 4, 1, 140, 160, 90},
                {128, 33, 2, 2, 118, 142, 70}, {131, 3, 4, 1, 140, 160, 90}, {132, 1, 2, 2, 118, 142, 70}, {131, 35, 4, 1, 140, 160, 90},
                {132, 33, 2, 2, 118, 142, 70}, {135, 3, 4, 1, 140, 160, 90}, {136, 1, 2, 2, 118, 142, 70}, {135, 35, 4, 1, 140, 160, 90},
                {136, 33, 2, 2, 118, 142, 70}, {136, 34, 2, 3, 186, 140, 190}, {139, 3, 4, 1, 140, 160, 90}, {140, 1, 2, 2, 118, 142, 70},
                {139, 35, 4, 1, 140, 160, 90}, {140, 36, 2, 2, 118, 142, 70}, {143, 3, 4, 1, 140, 160, 90}, {144, 1, 2, 2, 118, 142, 70},
                {143, 35, 4, 1, 140, 160, 90}, {144, 36, 2, 2, 118, 142, 70}, {147, 3, 4, 1, 140, 160, 90}, {148, 1, 2, 2, 118, 142, 70},
                {147, 35, 4, 1, 140, 160, 90}, {148, 36, 2, 2, 118, 142, 70}, {151, 3, 4, 1, 140, 160, 90}, {152, 4, 2, 2, 118, 142, 70},
                {151, 35, 4, 1, 140, 160, 90}, {152, 33, 2, 2, 118, 142, 70}, {155, 3, 4, 1, 140, 160, 90}, {156, 1, 2, 2, 118, 142, 70},
                {155, 35, 4, 1, 140, 160, 90}, {156, 36, 2, 2, 118, 142, 70}, {159, 3, 4, 1, 140, 160, 90}, {160, 4, 2, 2, 118, 142, 70},
                {159, 35, 4, 1, 140, 160, 90}, {160, 33, 2, 2, 118, 142, 70}, {163, 3, 4, 1, 140, 160, 90}, {164, 1, 2, 2, 118, 142, 70},
                {163, 35, 4, 1, 140, 160, 90}, {164, 36, 2, 2, 118, 142, 70}, {167, 3, 4, 1, 140, 160, 90}, {168, 1, 2, 2, 118, 142, 70},
                {167, 35, 4, 1, 140, 160, 90}, {168, 36, 2, 2, 118, 142, 70}, {171, 3, 4, 1, 140, 160, 90}, {172, 1, 2, 2, 118, 142, 70},
                {171, 35, 4, 1, 140, 160, 90}, {172, 36, 2, 2, 118, 142, 70}, {39, 3, 1, 4, 140, 160, 90}, {37, 4, 2, 2, 118, 142, 70},
                {172, 3, 1, 4, 140, 160, 90}, {173, 4, 2, 2, 118, 142, 70}, {173, 2, 2, 3, 186, 140, 190}, {39, 7, 1, 4, 140, 160, 90},
                {40, 8, 2, 2, 118, 142, 70}, {172, 7, 1, 4, 140, 160, 90}, {170, 8, 2, 2, 118, 142, 70}, {39, 11, 1, 4, 140, 160, 90},
                {40, 12, 2, 2, 118, 142, 70}, {172, 11, 1, 4, 140, 160, 90}, {170, 12, 2, 2, 118, 142, 70}, {39, 15, 1, 4, 140, 160, 90},
                {40, 16, 2, 2, 118, 142, 70}, {172, 15, 1, 4, 140, 160, 90}, {170, 16, 2, 2, 118, 142, 70}, {39, 19, 1, 4, 140, 160, 90},
                {37, 20, 2, 2, 118, 142, 70}, {172, 19, 1, 4, 140, 160, 90}, {170, 20, 2, 2, 118, 142, 70}, {39, 23, 1, 4, 140, 160, 90},
                {40, 24, 2, 2, 118, 142, 70}, {40, 22, 2, 3, 186, 140, 190}, {172, 23, 1, 4, 140, 160, 90}, {173, 24, 2, 2, 118, 142, 70},
                {39, 27, 1, 4, 140, 160, 90}, {40, 28, 2, 2, 118, 142, 70}, {172, 27, 1, 4, 140, 160, 90}, {170, 28, 2, 2, 118, 142, 70},
                {39, 31, 1, 4, 140, 160, 90}, {37, 32, 2, 2, 118, 142, 70}, {172, 31, 1, 4, 140, 160, 90}, {170, 32, 2, 2, 118, 142, 70},
                {173, 30, 2, 3, 186, 140, 190}};
    for (auto &q : vines) rect(q[0], q[1], q[2], q[3], C2D_Color32(q[4], q[5], q[6], 255));
    rect(42, 7, 132, 26, slot); // search bar, on every tab
    C2D_DrawCircleSolid(53, 19, 0, 6, dark);
    C2D_DrawCircleSolid(53, 19, 0, 4, C2D_Color32(190, 230, 245, 255));
    for (int k = 0; k < 4; k++) rect(57 + k * 2, 23 + k * 2, 3, 3, dark);
    text(invTab == 6 && *invQuery ? invQuery : "Search...", 68, 12, 0.45f, cream);
    if (hitBox(36, 0, 142, 40)) { invTab = 6; invPage = 0; invAskSearch = true; down = false; }
    for (int i = 0; i < 8; i++) {
        soft(i == invTab ? 0 : 3, tabY(i) + 1, i == invTab ? 38 : 33, 28, i == invTab ? panel : tabCol);
        for (int r = 0; r < 12; r++)
            for (int c = 0; c < 12; c++)
                if (tabArt[i][r][c] != '.') rect(7 + c * 2, tabY(i) + 3 + r * 2, 2, 2, tabColor(tabArt[i][r][c]));
    }
    const int top = 45, slots = 54;
    // one slot of the grid. returns true when tapped
    auto cell = [&](int k, const char *name, bool selected) {
        int x = 42 + (k % 9) * 30, y = top + (k / 9) * 30;
        soft(x, y, 29, 29, selected ? C2D_Color32(150, 100, 150, 255) : edge);
        soft(x + 2, y + 2, 25, 25, selected ? C2D_Color32(150, 176, 96, 255) : slot);
        bool hit = hitBox(x, y, 30, 30);
        if (hit) invNote = name;
        return hit;
    };
    auto num = [&](int k, int count) {
        char n[12];
        snprintf(n, sizeof(n), "%d", count);
        float x = 44 + (k % 9) * 30, y = top + 17 + (k / 9) * 30;
        text(n, x + 1, y + 1, 0.4f, dark);
        text(n, x, y, 0.4f, white);
    };
    if (invTab == 10) { // brewing stand: one glass bottle plus one ingredient
        int *have = v.have;
        const char *name[POTIONS] = {"Healing: 1 Glass + 1 Apple", "Speed: 1 Glass + 1 Soul sand", "Breathing: 1 Glass + 1 Raw fish"};
        int *in[POTIONS] = {v.food[4], &have[NEWBLOCK + 7], v.food[9]};
        text("Brewing stand", 46, 48, 0.5f, dark);
        for (int i = 0; i < POTIONS; i++) {
            const int y = 66 + i * 40;
            const bool can = v.creative || (have[GLASS] > 0 && *in[i] > 0);
            char line[48];
            soft(43, y, 268, 38, edge);
            soft(45, y + 2, 264, 34, can ? C2D_Color32(96, 140, 66, 255) : slot);
            text(name[i], 52, y + 5, 0.4f, white);
            snprintf(line, sizeof(line), "You have %d", potion[i]);
            text(line, 52, y + 22, 0.35f, cream);
            if (!hitBox(43, y, 268, 38)) continue;
            down = false;
            if (!can) { invNote = "Not enough materials"; continue; }
            if (!v.creative) have[GLASS]--, (*in[i])--;
            potion[i]++;
            savePotions();
            playSfx(SFX_CRAFT);
            invNote = "Brewed! Drink it in the Food tab";
        }
    } else if (invTab == 9) { // enchanting table: pay with levels and lapis
        int &lapis = v.have[NEWBLOCK + 15];
        static char need[48];
        char line[48];
        snprintf(line, sizeof(line), "Enchanting   Level %d   Lapis %d", xpLevel, lapis);
        text(line, 46, 48, 0.5f, dark);
        const char *name[3] = {"Sharpness", "Efficiency", "Protection"}, *missing[3] = {"Make a sword first", "Make a pickaxe first", "Put some armor on first"};
        const int at[3] = {SHARPNESS, EFFICIENCY, PROTECTION};
        const bool own[3] = {v.creative || (v.gear[0] & 1), v.creative || *v.pickaxe, v.creative || (v.gear[1] & 255)};
        for (int i = 0; i < 3; i++) {
            const int level = upGet(v.gear[1], at[i]), next = level + 1, y = 66 + i * 40;
            const bool can = own[i] && next <= 3 && (v.creative || (xpLevel >= enchantLevels(next) && lapis >= enchantLapis(next)));
            soft(43, y, 268, 38, edge);
            soft(45, y + 2, 264, 34, can ? C2D_Color32(96, 140, 66, 255) : slot);
            snprintf(line, sizeof(line), "%s %d/3", name[i], level);
            text(line, 52, y + 5, 0.4f, white);
            if (next > 3) snprintf(line, sizeof(line), "Max");
            else snprintf(line, sizeof(line), "%d levels + %d lapis", enchantLevels(next), enchantLapis(next));
            text(line, 52, y + 22, 0.35f, cream);
            if (next > 3 || !hitBox(43, y, 268, 38)) continue;
            down = false;
            if (!own[i]) { invNote = missing[i]; continue; }
            if (!can) {
                snprintf(need, sizeof(need), "Needs %d levels, %d lapis", enchantLevels(next), enchantLapis(next));
                invNote = need;
                continue;
            }
            if (!v.creative) spendLevels(enchantLevels(next)), lapis -= enchantLapis(next);
            upSet(v.gear[1], at[i], next);
            playSfx(SFX_CRAFT);
            invNote = "Enchanted!";
        }
    } else if (invTab == 8) { // furnace: each thing burns one plank or wood
        int *have = v.have;
        const char *what[9] = {"Raw iron > Ingot", "Raw gold > Ingot", "Sand > Glass", "Cobble > Stone", "Clay > Bricks", "Fish > Cooked fish", "Potato > Baked", "Apple > Baked", "Sweet potato > Baked"};
        int *in[9] = {&mineral[RAWIRON], &mineral[RAWGOLD], &have[SAND], &have[NEWBLOCK + 0], &have[NEWBLOCK + 11], v.food[9], v.food[8], v.food[4], &sweet.raw};
        int *out[9] = {&mineral[IRONINGOT], &mineral[GOLDINGOT], &have[GLASS], &have[STONE], &have[NEWBLOCK + 3], v.food[0], v.food[2], v.food[3], &sweet.cooked};
        char line[48];
        snprintf(line, sizeof(line), "Furnace   fuel: %d", have[PLANK] + have[WOOD]);
        text(line, 46, 48, 0.5f, dark);
        for (int i = 0; i < (sweetOn ? 9 : 8); i++) {
            int x = 43 + (i % 2) * 135, y = 64 + (i / 2) * 32;
            int *fuel = have[PLANK] > 0 ? &have[PLANK] : &have[WOOD];
            const bool can = v.creative || (*in[i] > 0 && *fuel > 0);
            soft(x, y, 133, 30, edge);
            soft(x + 2, y + 2, 129, 26, can ? C2D_Color32(190, 110, 50, 255) : slot);
            text(what[i], x + 8, y + 3, 0.38f, white);
            snprintf(line, sizeof(line), "Have %d > %d", *in[i], *out[i]);
            text(line, x + 8, y + 16, 0.33f, cream);
            if (!hitBox(x, y, 133, 30)) continue;
            down = false;
            if (!can) { invNote = *in[i] > 0 ? "Needs wood or planks to burn" : "Nothing to cook"; continue; }
            if (!v.creative) (*in[i])--, (*fuel)--;
            (*out[i])++;
            if (i < 2 && !v.creative) gainXp(1); // the XP for iron and gold comes from smelting
            playSfx(SFX_CRAFT);
            invNote = "Done!";
        }
    } else if (invTab == 7) { // cute extras: two rows of items
        int *have = v.have, *apple = v.food[4];
        for (int i = 0; i < 12; i++) {
            int item = 13 + i, k = i / 6 * 9 + i % 6;
            bool tap = cell(k, handNames[item], *v.hand == item);
            for (int p = 0; p < 256; p++) { // the item's own pixel art
                if (item == 13 && cocoOn()) {
                    if (coSword[p] >> 24 > 40) rect(44 + (i % 6) * 30 + (p % 16) * 1.5f, top + 2 + i / 6 * 30 + (p / 16) * 1.5f, 1.5f, 1.5f, coSword[p]);
                    continue;
                }
                char c = itemArt[item][p / 16][p % 16];
                if (c == '.') continue;
                bool dk = c >= 'A' && c <= 'Z';
                const u8 *col = itemColor(item, c - (dk ? 'A' : 'a'));
                int d = dk ? 42 : 100;
                rect(44 + (i % 6) * 30 + (p % 16) * 1.5f, top + 2 + i / 6 * 30 + (p / 16) * 1.5f, 1.5f, 1.5f,
                     C2D_Color32(col[0] * d / 100, col[1] * d / 100, col[2] * d / 100, 255));
            }
            int *stack = item >= TREAT ? &v.gear[2 + item - TREAT] : nullptr;
            if (stack && !v.creative) num(k, *stack);
            if (!tap) continue;
            if (item < TREAT) { // sword, axe, shovel, wand
                const int planks[4] = {2, 3, 1, 0}, sticks[4] = {1, 2, 2, 1}, glass[4] = {0, 0, 0, 1};
                const char *need[4] = {"Needs 2 Planks, 1 Stick", "Needs 3 Planks, 2 Sticks", "Needs 1 Plank, 2 Sticks", "Needs 1 Glass, 1 Stick"};
                if (!v.creative && !(v.gear[0] & (1 << i))) {
                    if (have[PLANK] < planks[i] || *v.sticks < sticks[i] || have[GLASS] < glass[i]) { invNote = need[i]; continue; }
                    have[PLANK] -= planks[i]; *v.sticks -= sticks[i]; have[GLASS] -= glass[i];
                    v.gear[0] |= 1 << i;
                    playSfx(SFX_CRAFT);
                }
            } else if (!v.creative && (*v.hand == item || *stack <= 0)) { // make one more
                const Treat &tr = treats[item - TREAT];
                int &milk = v.gear[2 + 6]; // cake takes a bucket of milk, as in Minecraft
                const int needMilk = item == CAKE_HAND ? 1 : 0;
                if (*v.wheat >= tr.wheat && *apple >= tr.apple && have[LEAF] >= tr.leaf && milk >= needMilk) {
                    milk -= needMilk;
                    *v.wheat -= tr.wheat; *apple -= tr.apple; have[LEAF] -= tr.leaf;
                    (*stack)++;
                    playSfx(SFX_CRAFT);
                } else if (*stack <= 0) { invNote = tr.cost; continue; }
            }
            *v.hand = item;
            *v.handPick = *v.pick;
            *v.open = false;
            snprintf(v.msg, 48, "Holding %s", handNames[item]);
        }
        const int k = 18; // third row: the firework rocket
        bool tap = cell(k, handNames[ROCKET_HAND], *v.hand == ROCKET_HAND);
        for (int p = 0; p < 256; p++) {
            char c = itemArt[ROCKET_HAND][p / 16][p % 16];
            if (c == '.') continue;
            const u8 *col = itemColors[c - 'a'];
            rect(44 + (p % 16) * 1.5f, top + 62 + (p / 16) * 1.5f, 1.5f, 1.5f, C2D_Color32(col[0], col[1], col[2], 255));
        }
        if (tap) {
            *v.hand = ROCKET_HAND;
            *v.handPick = *v.pick;
            *v.open = false;
            snprintf(v.msg, 48, "R to launch a firework");
        }
        { // spyglass: made once
            const bool got = v.creative || (v.gear[0] >> 18 & 1);
            bool tapGlass = cell(19, handNames[SPYGLASS_HAND], *v.hand == SPYGLASS_HAND);
            for (int p = 0; p < 256; p++) {
                char c = itemArt[SPYGLASS_HAND][p / 16][p % 16];
                if (c == '.') continue;
                const bool dk = c >= 'A' && c <= 'Z';
                const u8 *col = itemColors[c - (dk ? 'A' : 'a')];
                const int d = dk ? 42 : 100;
                rect(44 + 30 + (p % 16) * 1.5f, top + 62 + (p / 16) * 1.5f, 1.5f, 1.5f, C2D_Color32(col[0] * d / 100, col[1] * d / 100, col[2] * d / 100, 255));
            }
            if (tapGlass) {
                if (!got && (have[AMETHYST] < 1 || mineral[IRONINGOT] < 2)) invNote = "Needs 1 Amethyst, 2 Iron ingots";
                else {
                    if (!got) {
                        have[AMETHYST]--, mineral[IRONINGOT] -= 2;
                        v.gear[0] |= 1 << 18;
                        saveOres();
                        playSfx(SFX_CRAFT);
                    }
                    *v.hand = SPYGLASS_HAND;
                    *v.handPick = *v.pick;
                    *v.open = false;
                    snprintf(v.msg, 48, "Hold R to look far");
                }
            }
        }
        { // elytra: tap to take it off or put it back on
            const bool own = v.gear[0] >> 17 & 1;
            bool tapWings = cell(20, "Elytra", elytraWorn(v.gear[0]));
            static const char *wings[12] = {"....ee....ee....", "...eaae..eaae...", "..eaaaaeeaaaae..", ".eaabaaeeaabaae.",
                                            ".eaabaaeeaabaae.", "eaaabaaeeaabaaae", "eaabaaaeeaaabaae", "eaabaae..eaabaae",
                                            "eabaae....eaabae", "eabae......eabae", "eaee........eeae", ".e............e."};
            for (int p = 0; p < 192; p++) {
                const char c = wings[p / 16][p % 16];
                if (c == '.') continue;
                rect(44 + 60 + (p % 16) * 1.5f, top + 65 + (p / 16) * 1.5f, 1.5f, 1.5f,
                     c == 'e' ? C2D_Color32(66, 50, 96, 255) : c == 'b' ? C2D_Color32(108, 92, 146, 255) : C2D_Color32(170, 157, 194, 255));
            }
            if (tapWings) {
                if (!own) invNote = "Make it in the Crafting tab";
                else {
                    v.gear[0] ^= 1 << 19;
                    invNote = elytraWorn(v.gear[0]) ? "Elytra on: jump twice to glide" : "Elytra taken off";
                }
            }
        }
    } else if (invTab != 5) {
        int *own[3] = {v.pickaxe, v.hoe, v.sticks};
        const char *tool[3] = {"Pickaxe", "Hoe", "Sticks"};
        const int pic[10] = {I_FISH, I_BREAD, I_ROUND, I_ROUND, I_ROUND, I_ROUND, I_ROUND, I_CARROT, I_ROUND, I_FISH};
        const int col[10][3] = {{200,130,60}, {210,160,70}, {190,140,80}, {160,90,40}, {215,40,40}, {130,190,90}, {230,60,40}, {240,130,30}, {190,150,90}, {120,170,200}};
        // everything this tab shows. kind: 0 block, 1 tool, 2 food, 3 mob
        struct Entry { int kind, id; const char *name; } list[TYPES + 60 + KINDS];
        int n = 0, mobBudget = 2; // new mob pictures per frame
        auto add = [&](int kind, int id, const char *name, int tab) {
            if (invTab == tab || (invTab == 6 && matches(name, invQuery))) list[n++] = {kind, id, name};
        };
        for (int t = GRASS; t < TYPES; t++)
            if (placeable(t)) add(0, t, v.names[t], t >= BED && t <= MICROWAVE && !(t >= BIRCH && t <= REDWOOD) ? 2 : 0);
        const char *shape[4] = {"Sapling", "Ladder", "Wood stairs", "Stone stairs"};
        for (int i = 0; i < 4; i++) add(6, SAPLING + i, shape[i], 0);
        for (int i = 0; i <= MINERALS; i++) add(7, i, mineralNames[i], 0);
        for (int i = 0; i < 3; i++) add(1, i, tool[i], 1);
        add(4, 2, "Bone meal", 1);
        add(4, 3, "Bucket", 1), add(4, 4, "Water bucket", 1), add(4, 5, "Lava bucket", 1);
        add(4, 6, "Fishing rod", 1), add(4, 7, "Shears", 1);
        add(9, 0, "Totem", 1);
        if (sweetOn) add(4, 0, "Sweet potato seeds", 3), add(4, 1, "Baked sweet potato", 3);
        for (int i = 0; i < 10; i++) add(2, i, foodNames[i], 3);
        for (int i = 0; i < MCFOODS; i++) add(8, i, handNames[MCFOOD_HAND + i], 3);
        for (int i = 0; i < PET_TYPES + CRITTERS; i++)
            if (i >= PET_TYPES || pets[i].count) add(3, i, i < PET_TYPES ? pets[i].name : critterNames[i - PET_TYPES], i < PET_TYPES && pets[i].still ? 2 : 4);
        for (int i = 0; i < KINDS; i++) add(5, i, mobNames[i], 4); // wild mobs
        if (invPage * slots >= n) invPage = 0;
        for (int k = 0; k < slots; k++) {
            int at = invPage * slots + k;
            if (at >= n) { cell(k, "", false); continue; }
            const Entry &e = list[at];
            int item = e.kind == 1 ? e.id : e.kind == 2 ? 3 + e.id : e.kind == 4 ? SWEET_HAND + e.id : e.kind == 5 ? -2 : e.kind == 8 ? MCFOOD_HAND + e.id : -1; // number in items.h
            bool tap = cell(k, e.name, e.kind == 7 ? false : e.kind == 6 ? decoMode == e.id : *v.hand >= 0 ? item == *v.hand : e.kind == 0 && e.id == *v.pick && !decoMode);
            auto take = [&]() { // put it in your hand and close the menu
                *v.hand = item;
                *v.handPick = *v.pick;
                *v.open = false;
                snprintf(v.msg, 48, "Holding %s", e.name);
            };
            float x = 44.0f + (k % 9) * 30, y = top + 3.0f + (k / 9) * 30;
            if (e.kind == 9) { // totem: works by itself when your health runs out
                static bool armed = false;
                if (tap) {
                    if (totemCount() >= 9) invNote = "You can only carry 9 totems";
                    else if (v.creative) totemCount(1), invNote = "Totem added";
                    else if (gems.diamonds < 5) invNote = "A totem costs 5 diamonds";
                    else if (!armed) armed = true, invNote = "Tap again: 5 diamonds";
                    else armed = false, gems.diamonds -= 5, saveGems(), totemCount(1), invNote = "Totem ready!";
                }
                static const char *art[16] = {
                    "................", ".....yyyyyy.....", ".....ygyygy.....", ".....yyyyyy.....", "......yddy......", "..yyyyyyyyyyyy..",
                    ".yyyyydyydyyyyy.", ".yy..yyyyyy..yy.", ".....yydyyy.....", ".....yyyyyy.....", ".....yyddyy.....", "......yyyy......",
                    "......yyyy......", "......y..y......", "................", "................"};
                for (int q = 0; q < 256; q++) {
                    const char c = art[q / 16][q % 16];
                    if (c != '.') C2D_DrawRectSolid(x + q % 16 * 1.5f, y + q / 16 * 1.5f, 0, 1.5f, 1.5f,
                        c == 'y' ? C2D_Color32(246, 206, 70, 255) : c == 'g' ? C2D_Color32(40, 170, 80, 255) : C2D_Color32(170, 120, 30, 255));
                }
                num(k, totemCount());
            } else if (e.kind == 8) { // the newer foods: tap to hold, tap again to make more
                if (tap) {
                    bool ok = true;
                    if (v.creative) mcFood[e.id] += !mcFood[e.id] || *v.hand == item;
                    else if (*v.hand == item || !mcFood[e.id]) ok = mcFoodMake(e.id, v.food[4], v.food[7], v.food[8], v.wheat);
                    if (mcFood[e.id]) take();
                    if (!ok) invNote = mcFoodCost[e.id];
                }
                for (int q = 0; q < 256; q++) {
                    const char c = itemArt[item][q / 16][q % 16];
                    if (c == '.') continue;
                    const bool dk = c >= 'A' && c <= 'Z';
                    const u8 *col = itemColor(item, c - (dk ? 'A' : 'a'));
                    const int d = dk ? 42 : 100;
                    C2D_DrawRectSolid(x + q % 16 * 1.5f, y + q / 16 * 1.5f, 0, 1.5f, 1.5f, C2D_Color32(col[0] * d / 100, col[1] * d / 100, col[2] * d / 100, 255));
                }
                num(k, mcFood[e.id]);
            } else if (e.kind == 7) { // ores and ingots: tap to see what they are for
                const char *use[MINERALS + 1] = {"Smelt it into an iron ingot", "Smelt it into a gold ingot", "For rails, anvil and tools",
                                                 "For powered rails", "Villagers trade for these", "For armor and tools"};
                if (tap) invNote = use[e.id];
                drawMineral(e.id, x, y);
                num(k, e.id == DIAMONDGEM ? gems.diamonds : mineral[e.id]);
            } else if (e.kind == 6) { // sapling, ladder, stairs: R places them
                if (tap) {
                    if (v.creative && !decoStock[e.id]) decoStock[e.id] = 99;
                    if (decoStock[e.id]) {
                        decoMode = e.id;
                        railMode = 0;
                        *v.open = false;
                        snprintf(v.msg, 48, "R places it (%d)", decoStock[e.id]);
                    } else invNote = e.id == SAPLING ? "Break leaves to find one" : "Make it in the Crafting tab";
                }
                drawIcon(SHAPEICON + e.id - SAPLING, x, y - 1);
                if (!v.creative) num(k, decoStock[e.id]);
            } else if (e.kind == 0) {
                if (tap) {
                    *v.pick = e.id;
                    *v.hand = -1;
                    *v.open = false;
                    if (v.creative && !v.have[e.id]) v.have[e.id] = 1; // now it shows in your inventory
                    if (v.creative || v.have[e.id]) snprintf(v.msg, 48, "Holding %s", e.name);
                    else snprintf(v.msg, 48, "You have no %s yet", e.name);
                }
                drawIcon(e.id, x, y - 1);
                if (!v.creative) num(k, v.have[e.id]);
            } else if (e.kind == 1) {
                if (tap) {
                    if (v.creative && !*own[e.id]) *own[e.id] += e.id == 2 ? 8 : 1;
                    if (*own[e.id]) take();
                    else invNote = "Make it in the Crafting tab";
                }
                for (int q = 0; q < 256; q++) { // the same pictures as the item in your hand
                    const char c = itemArt[e.id][q / 16][q % 16];
                    if (c == '.') continue;
                    const bool dk = c >= 'A' && c <= 'Z';
                    const u8 *col = itemColor(e.id, c - (dk ? 'A' : 'a'));
                    const int d = dk ? 42 : 100;
                    C2D_DrawRectSolid(x + q % 16 * 1.5f, y + q / 16 * 1.5f, 0, 1.5f, 1.5f, C2D_Color32(col[0] * d / 100, col[1] * d / 100, col[2] * d / 100, 255));
                }
                num(k, *own[e.id]);
            } else if (e.kind == 2) {
                int &have = *v.food[e.id];
                if (tap && *v.hand != item && (have > 0 || v.creative)) { // first tap holds it
                    if (!have) have = 1;
                    take();
                } else if (tap && v.creative) have++;
                else if (tap && have > 0) take(); // hold R to eat it
                icon(x, y, pic[e.id], shade(col[e.id], 100), 3);
                num(k, have);
            } else if (e.kind == 5) {
                if (tap) {
                    if (!v.creative) invNote = "Summon mobs in Creative mode";
                    else {
                        *v.open = false;
                        strcpy(v.msg, summonWild(e.id, v.pos, v.yaw) ? "Mob summoned" : "No room for that mob");
                    }
                }
                if (!myMobIcon(e.id, x, y - 1, mobBudget)) mobIcon(e.id, x, y - 1); // yours first
            } else if (e.kind == 4) {
                if (tap) { // put it in your hand
                    if (v.creative || sweetCount(e.id)) take();
                    else invNote = e.id == 3 ? "Pour one out first" : e.id > 3 ? "Scoop some with an empty bucket" : e.id == 2 ? "Defeat monsters to get more" : e.id ? "Bake one in a furnace first" : "You have no seeds left";
                }
                sweetIcon(e.id, x, y);
                if (!v.creative) num(k, sweetCount(e.id));
            } else {
                if (tap) {
                    *v.open = false;
                    if (e.id < PET_TYPES && pets[e.id].still)
                        strcpy(v.msg, placeCopy(e.id, v.pos, v.yaw) ? "Furniture placed" : "No room for more furniture");
                    else {
                        summon(e.id, v.pos, v.yaw);
                        strcpy(v.msg, "Mob brought to you");
                    }
                }
                // critters are numbered after the add-on mobs
                if (e.id < PET_TYPES) drawIcon(TYPES + CRITTERS + e.id, x, y - 1);
                else critterIcon(e.id - PET_TYPES, x, y - 1, mobBudget);
                if (e.id < PET_TYPES) num(k, e.id + 1);
            }
        }
    } else {
        int *have = v.have, &sticks = *v.sticks, &wheat = *v.wheat;
        const char *recipes[18] = {"1 Wood > 4 Planks", "2 Planks > 4 Sticks", "3 Planks+2 Sticks > Pickaxe", "2 Sand > 1 Glass", "Stick+Wood > 4 Torches", "2 Planks+2 Sticks > Hoe", "3 Wheat > 1 Bread", "6 Planks > Door", "8 Planks > Chest", "1 Pink log > 4 Pink wood", "6 Pink wood > Pink door", "4 Pink wood > 3 Fences", "4 Planks > Craft table", "8 Stone > Furnace", "Iron+Stick > 16 Rails", "Iron+2 Stick+Torch > 6 Activ.", "Gold+Stick > 6 Powered", "1 Iron > Minecart"};
        const int iron = NEWBLOCK + 13, gold = NEWBLOCK + 12;
        int &ironBar = mineral[IRONINGOT], &goldBar = mineral[GOLDINGOT];
        const bool can[18] = {have[WOOD] > 0, have[PLANK] >= 2, !*v.pickaxe && have[PLANK] >= 3 && sticks >= 2, have[SAND] >= 2, sticks >= 1 && have[WOOD] >= 1, !*v.hoe && have[PLANK] >= 2 && sticks >= 2, wheat >= 3, have[PLANK] >= 6, have[PLANK] >= 8, have[LOGP] > 0, have[PLANKP] >= 6, have[PLANKP] >= 4, v.creative || have[PLANK] >= 4, v.creative || have[STONE] >= 8,
            v.creative || railStock[0] || (ironBar && sticks), v.creative || railStock[2] || (ironBar && sticks >= 2 && have[TORCH]),
            v.creative || railStock[1] || (goldBar && sticks), v.creative || cart.owned || ironBar};
        const int out[18] = {PLANK, 0, 0, GLASS, TORCH, 0, 0, DOOR, CHEST, PLANKP, DOORP, FENCEP, PLANK, STONE, iron, TORCH, gold, iron};
        const bool hadCart = cart.owned;
        soft(236, 224, 76, 15, edge);
        text(craftPage == 6 ? "< Back" : "More >", 254, 227, 0.33f, cream);
        if (hitBox(236, 224, 76, 15)) craftPage = (craftPage + 1) % 7, down = false;
        const char *extra[4] = {"3 Iron ingots > Anvil", "1 Iron ingot > 2 Name tags", "6 Planks+Stick > 3 Signs", "8 Sticks > Item frame"};
        for (int i = 0; craftPage == 1 && i < 4; i++) {
            const int kind = ANVIL + i, y = 44 + i * 30, metal = NEWBLOCK + 13;
            const bool enough = i == 0 ? mineral[IRONINGOT] >= 3 : i == 1 ? mineral[IRONINGOT] >= 1 : i == 2 ? have[PLANK] >= 6 && sticks : sticks >= 8;
            soft(43, y, 268, 28, edge);
            soft(45, y + 2, 264, 24, v.creative || enough || decoStock[kind] ? C2D_Color32(96, 140, 66, 255) : slot);
            drawIcon(i < 2 ? metal : PLANK, 49, y + 2);
            text(extra[i], 78, y + 9, 0.38f, cream);
            if (!(v.creative || enough || decoStock[kind]) || !hitBox(43, y, 268, 28)) continue;
            down = false;
            if (v.creative) decoStock[kind] = 99;
            else if (enough) {
                if (i == 0) mineral[IRONINGOT] -= 3;
                else if (i == 1) mineral[IRONINGOT]--;
                else if (i == 2) have[PLANK] -= 6, sticks--;
                else sticks -= 8;
                decoStock[kind] += i == 1 ? 2 : i == 2 ? 3 : 1;
            }
            playSfx(SFX_CRAFT);
            *v.open = false;
            if (kind == NAMETAG) strcpy(v.msg, "Name it on an anvil (R)");
            else {
                decoMode = kind;
                railMode = 0;
                snprintf(v.msg, 48, "R places it (%d)", decoStock[kind]);
            }
        }
        for (int i = 0; craftPage == 0 && i < 18; i++) {
            int x = 43 + (i % 2) * 135, y = 44 + (i / 2) * 20;
            soft(x, y, 133, 19, edge);
            soft(x + 2, y + 2, 129, 15, can[i] ? C2D_Color32(96, 140, 66, 255) : slot);
            if (out[i]) { // small picture of what you get
                drawIcon(out[i], x + 2, y, 0.75f);
            } else icon(x + 3, y + 1, i == 1 ? I_STICK : i == 2 ? I_PICK : i == 5 ? I_HOE : I_BREAD, i == 6 ? C2D_Color32(210, 160, 70, 255) : steel, 2);
            text(recipes[i], x + 21, y + 6, 0.29f, cream);
            if (!can[i] || !hitBox(x, y, 133, 19)) continue;
            down = false;
            if (i == 17) { // minecart: made once, then it can be called to another rail
                if (!cartPlace(v.pos, v.yaw)) { invNote = "Face a rail first"; continue; }
                if (!v.creative && !hadCart) ironBar--;
                playSfx(SFX_CRAFT);
                *v.open = false;
                strcpy(v.msg, "Minecart ready! A to get in");
                continue;
            }
            if (i >= 14) { // rails: craft a batch, then lay them with R
                const int kind = i == 14 ? 1 : i == 15 ? 3 : 2;
                int &stock = railStock[kind - 1];
                if (v.creative) stock = 99;
                else if (i == 14 && ironBar && sticks) ironBar--, sticks--, stock += 16;
                else if (i == 15 && ironBar && sticks >= 2 && have[TORCH]) ironBar--, sticks -= 2, have[TORCH]--, stock += 6;
                else if (i == 16 && goldBar && sticks) goldBar--, sticks--, stock += 6;
                railMode = kind;
                decoMode = 0;
                playSfx(SFX_CRAFT);
                *v.open = false;
                snprintf(v.msg, 48, "R lays rails (%d)", stock);
                continue;
            }
            if (i >= 12) { // crafting table or furnace: set down in front of you
                if (!placeStation(v.pos, v.yaw, i == 12 ? CRAFT_TABLE : FURNACE)) { invNote = "No room in front of you"; continue; }
                if (!v.creative) have[i == 12 ? PLANK : STONE] -= i == 12 ? 4 : 8;
                playSfx(SFX_CRAFT);
                *v.open = false;
                strcpy(v.msg, i == 12 ? "Crafting table placed! R to use" : "Furnace placed! R to use");
                continue;
            }
            playSfx(SFX_CRAFT);
            switch (i) {
                case 0: have[WOOD]--; have[PLANK] += 4; break;
                case 1: have[PLANK] -= 2; sticks += 4; break;
                case 2: have[PLANK] -= 3; sticks -= 2; *v.pickaxe = 1; break;
                case 3: have[SAND] -= 2; have[GLASS]++; break;
                case 4: sticks--; have[WOOD]--; have[TORCH] += 4; break;
                case 5: have[PLANK] -= 2; sticks -= 2; *v.hoe = 1; break;
                case 6: wheat -= 3; (*v.bread)++; break;
                case 7: have[PLANK] -= 6; have[DOOR]++; break;
                case 8: have[PLANK] -= 8; have[CHEST]++; break;
                case 9: have[LOGP]--; have[PLANKP] += 4; break;
                case 10: have[PLANKP] -= 6; have[DOORP]++; break;
                default: have[PLANKP] -= 4; have[FENCEP] += 3; break;
            }
        }
    }
    if (invTab == 5 && *v.open && craftPage == 1) { // TNT, under the other extras
        const bool can = v.creative || (v.have[SAND] >= 4 && v.have[TORCH] >= 1);
        soft(43, 164, 268, 28, edge);
        soft(45, 166, 264, 24, can ? C2D_Color32(96, 140, 66, 255) : slot);
        drawIcon(TNT, 49, 166);
        text("4 Sand+1 Torch > 1 TNT", 78, 173, 0.38f, cream);
        if (can && hitBox(43, 164, 268, 28)) {
            if (!v.creative) v.have[SAND] -= 4, v.have[TORCH]--, v.have[TNT]++;
            else if (!v.have[TNT]) v.have[TNT] = 1;
            playSfx(SFX_CRAFT);
            *v.pick = TNT;
            *v.hand = -1;
            *v.open = false;
            strcpy(v.msg, "R places it, START lights it");
        }
    }
    if (invTab == 5 && *v.open && craftPage == 1) { // elytra: made once
        const bool own = v.gear[0] >> 17 & 1, can = !own && (v.creative || gems.diamonds >= 5);
        soft(43, 194, 268, 28, edge);
        soft(45, 196, 264, 24, can ? C2D_Color32(96, 140, 66, 255) : slot);
        quad(57, 199, 60, 201, 56, 218, 47, 214, C2D_Color32(190, 180, 205, 255)); // two wings
        quad(63, 199, 60, 201, 64, 218, 73, 214, C2D_Color32(190, 180, 205, 255));
        text(own ? "Elytra: jump twice to glide" : "5 Diamonds > Elytra", 78, 203, 0.38f, cream);
        if (can && hitBox(43, 194, 268, 28)) {
            if (!v.creative) gems.diamonds -= 5, saveGems();
            v.gear[0] = (v.gear[0] | 1 << 17) & ~(1 << 19);
            playSfx(SFX_CRAFT);
            *v.open = false;
            strcpy(v.msg, "Jump twice to glide!");
        }
    }
    if (invTab == 5 && *v.open && craftPage == 2) { // ladder, stairs, better tools, enchanting table
        const int iron = NEWBLOCK + 13;
        for (int i = 0; i < 6; i++) {
            const int y = 44 + i * 30;
            static char line[6][48];
            const char *why = "Not enough materials";
            bool can = false;
            int *have = nullptr, cost = 0, sticks = 0, next = 0, at = 0;
            if (i < 3) { // ladder, wood stairs, stone stairs
                const char *recipe[3] = {"7 Sticks > 3 Ladders", "6 Planks > 4 Wood stairs", "6 Stone > 4 Stone stairs"};
                snprintf(line[i], sizeof(line[i]), "%s", recipe[i]);
                can = v.creative || (i == 0 ? *v.sticks >= 7 : v.have[i == 1 ? PLANK : STONE] >= 6);
            } else if (i < 5) { // pickaxe, sword: one tier at a time
                at = i == 3 ? PICK_TIER : SWORD_TIER;
                next = upGet(v.gear[1], at) + 1;
                cost = i == 3 ? 3 : 2, sticks = i == 3 ? 2 : 1;
                const char *tool = i == 3 ? "pickaxe" : "sword", *what = next == 1 ? "Stone" : next == 2 ? "Iron" : "Diamond";
                have = next == 1 ? &v.have[STONE] : next == 2 ? &mineral[IRONINGOT] : &gems.diamonds;
                const bool own = v.creative || (i == 3 ? *v.pickaxe : v.gear[0] & 1);
                if (next > 3) snprintf(line[i], sizeof(line[i]), "Diamond %s (best)", tool);
                else snprintf(line[i], sizeof(line[i]), "%d %s+%d Stick > %s %s", cost, what, sticks, what, tool);
                can = next <= 3 && own && (v.creative || (*have >= cost && *v.sticks >= sticks));
                if (!own) why = i == 3 ? "Make a pickaxe first" : "Make a sword in Cute items";
            } else {
                snprintf(line[i], sizeof(line[i]), "4 Obsidian+2 Diamond > Enchant table");
                can = v.creative || (v.have[ENCHANT_BLOCK] >= 4 && gems.diamonds >= 2);
            }
            soft(43, y, 268, 28, edge);
            soft(45, y + 2, 264, 24, can ? C2D_Color32(96, 140, 66, 255) : slot);
            if (i < 3) drawIcon(SHAPEICON + 1 + i, 49, y + 2);
            else if (i == 5) drawIcon(ENCHANT_BLOCK, 49, y + 2);
            else for (int q = 0; q < 256; q++) { // the tool's own picture
                const int item = i == 3 ? 0 : 13;
                const char px = itemArt[item][q / 16][q % 16];
                if (px == '.') continue;
                const bool dk = px >= 'A' && px <= 'Z';
                const u8 *col = itemColor(item, px - (dk ? 'A' : 'a'));
                const int d = dk ? 42 : 100;
                C2D_DrawRectSolid(49 + q % 16 * 1.5f, y + 2 + q / 16 * 1.5f, 0, 1.5f, 1.5f, C2D_Color32(col[0] * d / 100, col[1] * d / 100, col[2] * d / 100, 255));
            }
            text(line[i], 78, y + 9, 0.38f, cream);
            if (!hitBox(43, y, 268, 28)) continue;
            down = false;
            if (!can) { if (next <= 3) invNote = why; continue; }
            if (i < 3) {
                const int kind = LADDER + i;
                if (v.creative) decoStock[kind] = 99;
                else {
                    if (i == 0) *v.sticks -= 7;
                    else v.have[i == 1 ? PLANK : STONE] -= 6;
                    decoStock[kind] += i == 0 ? 3 : 4;
                }
                decoMode = kind;
                railMode = 0;
                *v.open = false;
                snprintf(v.msg, 48, "R places it (%d)", decoStock[kind]);
            } else if (i < 5) {
                if (!v.creative) {
                    *have -= cost;
                    *v.sticks -= sticks;
                    if (next == 3) saveGems();
                }
                upSet(v.gear[1], at, next);
                toolsShown = v.gear[1];
                invNote = "Upgraded!";
            } else {
                if (!placeStation(v.pos, v.yaw, ENCHANT_TABLE)) { invNote = "No room in front of you"; continue; }
                if (!v.creative) v.have[ENCHANT_BLOCK] -= 4, gems.diamonds -= 2, saveGems();
                *v.open = false;
                strcpy(v.msg, "Enchant table placed! R to use");
            }
            playSfx(SFX_CRAFT);
        }
    }
    if (invTab == 5 && *v.open && craftPage == 3) { // nine make a block, and a block gives nine back
        const char *recipe[6] = {"9 Iron ingots > Iron block", "Iron block > 9 Iron ingots", "9 Gold ingots > Gold block",
                                 "Gold block > 9 Gold ingots", "9 Diamonds > Diamond block", "Diamond block > 9 Diamonds"};
        for (int i = 0; i < 6; i++) {
            const int y = 44 + i * 30, kind = i / 2, block = NEWBLOCK + (kind == 0 ? 13 : kind == 1 ? 12 : 14);
            const bool pack = i % 2 == 0;
            int &loose = kind == 0 ? mineral[IRONINGOT] : kind == 1 ? mineral[GOLDINGOT] : gems.diamonds;
            // creative blocks are free, so they can't be turned into diamonds you keep in every world
            const bool can = pack ? v.creative || loose >= 9 : !v.creative && v.have[block] > 0;
            soft(43, y, 268, 28, edge);
            soft(45, y + 2, 264, 24, can ? C2D_Color32(96, 140, 66, 255) : slot);
            if (pack) drawIcon(block, 49, y + 2);
            else drawMineral(kind == 0 ? IRONINGOT : kind == 1 ? GOLDINGOT : DIAMONDGEM, 49, y + 2);
            text(recipe[i], 78, y + 9, 0.38f, cream);
            if (!can || !hitBox(43, y, 268, 28)) continue;
            down = false;
            if (pack) {
                if (!v.creative) loose -= 9;
                v.have[block]++;
            } else v.have[block]--, loose += 9;
            if (kind == 2 && !v.creative) saveGems();
            playSfx(SFX_CRAFT);
            invNote = "Done!";
        }
    }
    if (invTab == 5 && *v.open && craftPage == 4) { // house things
        const char *recipe[3] = {"6 Stone + 2 Wood > Fireplace", "4 Stone > 3 Chimney", "3 Planks > 2 Flower boxes"};
        for (int i = 0; i < 3; i++) {
            const int y = 44 + i * 30, kind = FIREPLACE + i;
            const bool enough = i == 0 ? v.have[STONE] >= 6 && v.have[WOOD] >= 2 : i == 1 ? v.have[STONE] >= 4 : v.have[PLANK] >= 3;
            const bool can = v.creative || enough || decoStock[kind];
            char line[64];
            soft(43, y, 268, 28, edge);
            soft(45, y + 2, 264, 24, can ? C2D_Color32(96, 140, 66, 255) : slot);
            snprintf(line, sizeof(line), "%s (%d)", recipe[i], decoStock[kind]);
            text(line, 52, y + 9, 0.38f, cream);
            if (!hitBox(43, y, 268, 28)) continue;
            down = false;
            if (!can) { invNote = "Not enough materials"; continue; }
            if (v.creative) decoStock[kind] = 99;
            else if (!decoStock[kind]) { // make some, or use the ones you already have
                if (i == 0) v.have[STONE] -= 6, v.have[WOOD] -= 2;
                else if (i == 1) v.have[STONE] -= 4;
                else v.have[PLANK] -= 3;
                decoStock[kind] += i == 0 ? 1 : i == 1 ? 3 : 2;
                playSfx(SFX_CRAFT);
            }
            decoMode = kind;
            railMode = 0;
            *v.open = false;
            snprintf(v.msg, 48, "R places it (%d)", decoStock[kind]);
        }
    }
    if (invTab == 5 && *v.open && craftPage == 5) { // cottage and library pieces
        const char *recipe[6] = {"4 Stone + 2 Sand > 4 Brick roof", "3 Planks + 1 Glass > 2 Windows", "3 Planks > 2 Shutters",
                                 "2 Planks + 1 Leaves > 2 Book piles", "1 Torch + 1 Planks > 4 Fairy lights", "4 Planks > 3 Awnings"};
        for (int i = 0; i < 6; i++) {
            const int y = 44 + i * 30, kind = BRICKROOF + i;
            int *a = i == 0 ? &v.have[STONE] : i == 4 ? &v.have[TORCH] : &v.have[PLANK];
            int *b = i == 0 ? &v.have[SAND] : i == 1 ? &v.have[GLASS] : i == 3 ? &v.have[LEAF] : i == 4 ? &v.have[PLANK] : nullptr;
            const int na = i == 0 || i == 5 ? 4 : i == 1 || i == 2 ? 3 : i == 3 ? 2 : 1, nb = i == 0 ? 2 : 1;
            const int made = i == 0 || i == 4 ? 4 : i == 5 ? 3 : 2;
            const bool enough = *a >= na && (!b || *b >= nb);
            const bool can = v.creative || enough || decoStock[kind];
            char line[64];
            soft(43, y, 268, 28, edge);
            soft(45, y + 2, 264, 24, can ? C2D_Color32(96, 140, 66, 255) : slot);
            snprintf(line, sizeof(line), "%s (%d)", recipe[i], decoStock[kind]);
            text(line, 50, y + 9, 0.36f, cream);
            if (!hitBox(43, y, 268, 28)) continue;
            down = false;
            if (!can) { invNote = "Not enough materials"; continue; }
            if (v.creative) decoStock[kind] = 99;
            else if (!decoStock[kind]) {
                *a -= na;
                if (b) *b -= nb;
                decoStock[kind] += made;
                playSfx(SFX_CRAFT);
            }
            decoMode = kind;
            railMode = 0;
            *v.open = false;
            snprintf(v.msg, 48, "R places it (%d)", decoStock[kind]);
        }
    }
    if (invTab == 5 && *v.open && craftPage == 6) { // aesthetic things
        const char *recipe[3] = {"2 Planks + 1 Glass > 2 Wind chimes", "1 Glass > 2 Teacups", "2 Planks + 1 Glass > 1 Cake stand"};
        for (int i = 0; i < 3; i++) {
            const int y = 44 + i * 30, kind = WINDCHIME + i, planks = i == 1 ? 0 : 2;
            const bool enough = v.have[PLANK] >= planks && v.have[GLASS] >= 1, can = v.creative || enough || decoStock[kind];
            char line[64];
            soft(43, y, 268, 28, edge);
            soft(45, y + 2, 264, 24, can ? C2D_Color32(96, 140, 66, 255) : slot);
            snprintf(line, sizeof(line), "%s (%d)", recipe[i], decoStock[kind]);
            text(line, 50, y + 9, 0.36f, cream);
            if (!hitBox(43, y, 268, 28)) continue;
            down = false;
            if (!can) { invNote = "Not enough materials"; continue; }
            if (v.creative) decoStock[kind] = 99;
            else if (!decoStock[kind]) {
                v.have[PLANK] -= planks, v.have[GLASS]--;
                decoStock[kind] += i == 2 ? 1 : 2;
                playSfx(SFX_CRAFT);
            }
            decoMode = kind;
            railMode = 0;
            *v.open = false;
            snprintf(v.msg, 48, "R places it (%d)", decoStock[kind]);
        }
    }
    if (invTab == 1) { // armor: tap a piece to make the next tier
        const char *pieces[4] = {"Helmet", "Chest", "Legs", "Boots"}, *tiers[4] = {"None", "Wood", "Stone", "Diamond"};
        const int blocks[4] = {5, 8, 7, 4}, stonesOfLight[4] = {2, 4, 3, 1};
        static char need[48];
        char line[32];
        snprintf(line, sizeof(line), "Armor blocks %d%% of mob hits", armorBlock(v.gear[1]));
        text(line, 46, 84, 0.45f, dark);
        for (int i = 0; i < 4; i++) {
            int x = 44 + i * 67, tier = armorTier(v.gear[1], i), next = tier + 1;
            soft(x, 100, 65, 92, edge);
            soft(x + 2, 102, 61, 88, slot);
            text(pieces[i], x + 8, 104, 0.4f, dark);
            drawArmor(i, tier, x + 16, 118, 4);
            text(tiers[tier], x + 8, 154, 0.4f, white);
            if (next > 3) { text("Best!", x + 8, 172, 0.4f, cream); continue; }
            int cost = next == 3 ? stonesOfLight[i] : blocks[i];
            const char *what = next == 1 ? "Planks" : next == 2 ? "Stone" : "Diamond";
            snprintf(line, sizeof(line), "%d %s", cost, what);
            text(line, x + 6, 172, 0.38f, cream);
            if (!hitBox(x, 100, 65, 92)) continue;
            down = false;
            if (!v.creative) {
                int *have = next == 1 ? &v.have[PLANK] : next == 2 ? &v.have[STONE] : &gems.diamonds;
                if (*have < cost) {
                    snprintf(need, sizeof(need), "Needs %d %s", cost, what);
                    invNote = need;
                    continue;
                }
                *have -= cost;
            }
            v.gear[1] = (v.gear[1] & ~(3 << (i * 2))) | (next << (i * 2));
            playSfx(SFX_CRAFT);
            invNote = "Armor on!";
        }
    }
    if (invTab == 3 && *v.open) { // make a brewing stand, and drink your potions
        int *have = v.have;
        const bool can = v.creative || (have[STONE] >= 3 && have[GLASS] >= 1);
        soft(43, 160, 268, 28, edge);
        soft(45, 162, 264, 24, can ? C2D_Color32(96, 140, 66, 255) : slot);
        text("3 Stone + 1 Glass > Brewing stand", 52, 169, 0.38f, cream);
        if (hitBox(43, 160, 268, 28)) {
            down = false;
            if (!can) invNote = "Needs 3 Stone, 1 Glass";
            else if (!placeStation(v.pos, v.yaw, BREW_STAND)) invNote = "No room in front of you";
            else {
                if (!v.creative) have[STONE] -= 3, have[GLASS]--;
                playSfx(SFX_CRAFT);
                *v.open = false;
                strcpy(v.msg, "Brewing stand placed! R to use");
            }
        }
        const char *label[POTIONS] = {"Healing", "Speed", "Breathing"};
        for (int i = 0; i < POTIONS; i++) {
            const int x = 43 + i * 90;
            char line[32];
            soft(x, 192, 88, 28, edge);
            soft(x + 2, 194, 84, 24, v.creative || potion[i] ? C2D_Color32(150, 100, 150, 255) : slot);
            snprintf(line, sizeof(line), "%s x%d", label[i], potion[i]);
            text(line, x + 6, 201, 0.38f, white);
            if (!hitBox(x, 192, 88, 28)) continue;
            down = false;
            if (v.creative || potion[i]) potionAsk = i;
            else invNote = "Brew it at a brewing stand";
        }
    }
    if (invTab != 5) text(invNote, 44, 226, 0.4f, dark);
}
}
