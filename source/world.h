#pragma once
#include "sfx.h"
#include "packs.h"
#include "diamonds.h"
#include "upgrades.h"
#include "dreamsky.h"
#include "pathblocks.h"
#include <3ds.h>
#include <citro2d.h>
#include "coconut.h"
#include "cute.h"
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cctype>
#include <cstring>

extern "C" const u8 vshader_shbin[];
extern "C" const u32 vshader_shbin_size;

// Shader packs. Numbers: light R G B (100 = normal), sky R G B, horizon R G B, haze
struct Shader { int v[10]; };
const int SHADERS = 3;
const int AERO = 3; // shaderPick while Frutiger Aero is on
// bit in "owned" for each shader (bits 0 to 4 were old shaders, bit 5 is the skin pack)
static int shaderBit(int i) { return 1 << (6 + i); }
static Shader shaderPacks[SHADERS] = {
    {{116, 108,  94,   80, 165, 200,  255, 205, 125,  14}},  // Aether Glow
    {{118, 108,  96,   55, 130, 235,  195, 225, 250,   6}},  // Clear Day: warm BSL-style light, same sky and haze
    {{110, 114, 114,   42, 148, 232,  184, 228, 246,   5}},  // Frutiger Aero: glossy blue and green
};
static int shaderPick = 0; // 0 = off
static int shaderNow() { return shaderOn ? shaderPick : 0; } // the pack in use in the world
static int coins = 50, owned = 0; // owned: one bit per shader

// The packs are built in. An optional file on the SD card replaces a built-in one: shaders/aether.txt
static void loadShaders() {
    for (int i = 0; i < SHADERS; i++) {
        const char *path = i == 2 ? "sdmc:/3ds/BlockWorld3D/shaders/aero.txt" : i ? "sdmc:/3ds/BlockWorld3D/shaders/clearday.txt" : "sdmc:/3ds/BlockWorld3D/shaders/aether.txt";
        FILE *f = fopen(path, "r");
        if (!f) continue;
        Shader s;
        int n = 0;
        while (n < 10 && fscanf(f, " %d ,", &s.v[n]) == 1 && s.v[n] >= 0 && s.v[n] <= 255) n++;
        if (n == 10) shaderPacks[i] = s;
        fclose(f);
    }
    if (FILE *f = fopen("sdmc:/3ds/BlockWorld3D/shop.cfg", "r")) {
        if (fscanf(f, "%d %d %d", &coins, &owned, &shaderPick) != 3) { coins = 50; owned = shaderPick = 0; }
        fclose(f);
    }
    if (shaderPick < 0 || shaderPick > SHADERS || (shaderPick && !(owned & shaderBit(shaderPick - 1)))) shaderPick = 0;
}
static void saveShop() {
    if (FILE *f = fopen("sdmc:/3ds/BlockWorld3D/shop.cfg", "w")) {
        fprintf(f, "%d %d %d\n", coins, owned, shaderPick);
        fclose(f);
    }
}

static int barStart = 0; // first block shown on the 9 slot hotbar
static void drawMySkin(float cx, float y, float s); // your skin, from skin.h
static void scene(int frame, float left, bool petals); // the main menu panorama, from main.cpp
namespace bw {
struct Save { u32 magic; float x, y, z, yaw, pitch, time; int health, hunger, apples, creative, sticks, pickaxe, have[32]; };
const u32 MAGIC = 0x35575742, PREVMAGIC = 0x34575742, OLDMAGIC = 0x33575742; // 112, 80 and 48 wide
const int W = 112, H = 24, D = 112;
const int PREV = 80; // world width before it was made bigger, so old saves still load
typedef unsigned short Block; // two bytes, so there can be up to 65536 block kinds
static Block map[W][H][D];
static unsigned char off[W][H][D]; // lantern, candle, TV: 1 = switched off. Wheat: how far it has grown
// saves keep one byte per block where old versions expect it. The high bytes go at the end of the file
const u32 HIGHMAGIC = 0x48474948;
static void writeBytes(FILE *f, const Block (*m)[H][D], int shift) {
    static u8 slice[H][D];
    for (int x = 0; x < W; x++) {
        for (int y = 0; y < H; y++)
            for (int z = 0; z < D; z++) slice[y][z] = m[x][y][z] >> shift;
        fwrite(slice, sizeof(slice), 1, f);
    }
}
static bool readBytes(FILE *f, Block (*m)[H][D], int shift) { // shift 0 first, then 8
    static u8 slice[H][D];
    for (int x = 0; x < W; x++) {
        if (fread(slice, sizeof(slice), 1, f) != 1) return false;
        for (int y = 0; y < H; y++)
            for (int z = 0; z < D; z++) m[x][y][z] = shift ? m[x][y][z] | slice[y][z] << 8 : slice[y][z];
    }
    return true;
}
// achievements you earn while playing, shared by all worlds
enum { ACH_HARVEST = 1, ACH_FEED = 2, ACH_NETHER = 4, ACH_DRAGON = 8 };
static int achBits() {
    int b = 0;
    if (FILE *f = fopen("sdmc:/3ds/BlockWorld3D/ach.bin", "rb")) {
        if (fread(&b, sizeof(b), 1, f) != 1) b = 0;
        fclose(f);
    }
    return b;
}
static void earn(int bit) {
    const int b = achBits();
    if (b & bit) return;
    const int now = b | bit;
    if (FILE *f = fopen("sdmc:/3ds/BlockWorld3D/ach.bin", "wb")) { fwrite(&now, sizeof(now), 1, f); fclose(f); }
}
enum { AIR, GRASS, DIRT, STONE, WOOD, LEAF, PLANK, SAND, GLASS, ROSE, DAISY, TORCH, WATER, BED, TABLE, CHAIR, RUG, LANTERN, DRESSER, STOOL, SHELF, POT, PAINTING, CANDLE, VINES, BIRCH, OAK, REDWOOD, SOFA, ARMCHAIR, ROCKER, TV, LOWTABLE, CURTAIN, FRIDGE, STOVE, SINK, MICROWAVE, FARMLAND, CROP, CARROT, POTATO, TOMATO, CABBAGE, SEAGRASS, DOOR, CHEST, PLANKP, LOGP, LEAFP, FENCEP, BLOOM, DOORP, NEWBLOCK, CORAL = NEWBLOCK + 37, TNT = CORAL + 5, PINKGLASS, AMETHYST, BLUEGLASS, PURPLEGLASS, GREENGLASS, YELLOWGLASS, REDGLASS, WHITEGLASS, GAP, PORTALID, MORE, TYPES = MORE + 188 };
static_assert(TYPES <= 65536, "block numbers are stored in two bytes"); // 5 coral blocks end the new blocks
// the building blocks. tinted ones share a pale picture and get their color when drawn
struct NewBlock { const char *name; int tile; bool tint; int rgb[3]; };
static const NewBlock newBlocks[225] = {
    {"Cobble", 57, false, {140, 140, 142}},
    {"Gravel", 63, true, {150, 142, 140}},
    {"Sandstone", 56, true, {226, 208, 150}},
    {"Bricks", 58, false, {166, 84, 66}},
    {"Bookshelf", 59, false, {170, 132, 80}},
    {"Obsidian", 57, true, {56, 36, 84}},
    {"Netherrack", 63, true, {150, 56, 52}},
    {"Soul sand", 63, true, {108, 82, 66}},
    {"Glowstone", 62, false, {240, 196, 110}},
    {"Jack lamp", 61, false, {222, 132, 30}},
    {"Snow", 56, true, {250, 252, 255}},
    {"Clay", 56, true, {160, 166, 182}},
    {"Gold", 60, true, {255, 214, 64}},
    {"Iron", 60, true, {228, 228, 230}},
    {"Diamond", 60, true, {104, 232, 224}},
    {"Lapis", 60, true, {44, 82, 190}},
    {"White wool", 56, true, {236, 238, 238}},
    {"Lt grey wool", 56, true, {160, 164, 164}},
    {"Dk grey wool", 56, true, {72, 76, 80}},
    {"Black wool", 56, true, {32, 30, 34}},
    {"Red wool", 56, true, {172, 46, 42}},
    {"Orange wool", 56, true, {232, 122, 32}},
    {"Yellow wool", 56, true, {240, 200, 40}},
    {"Lime wool", 56, true, {100, 196, 50}},
    {"Green wool", 56, true, {80, 110, 36}},
    {"Cyan wool", 56, true, {30, 140, 160}},
    {"Lt blue wool", 56, true, {100, 150, 220}},
    {"Blue wool", 56, true, {48, 60, 160}},
    {"Purple wool", 56, true, {132, 52, 180}},
    {"Magenta wool", 56, true, {188, 70, 180}},
    {"Pink wool", 56, true, {236, 150, 170}},
    {"Brown wool", 56, true, {114, 74, 44}},
    {"Blue coral block", 63, true, {60, 106, 224}},
    {"Pink coral block", 63, true, {240, 126, 178}},
    {"Purple coral block", 63, true, {182, 62, 206}},
    {"Red coral block", 63, true, {204, 52, 66}},
    {"Yellow coral block", 63, true, {238, 210, 72}},
    {"Granite", 63, true, {168, 112, 94}},
    {"Diorite", 63, true, {208, 208, 204}},
    {"Andesite", 63, true, {136, 138, 138}},
    {"Deepslate", 57, true, {112, 112, 122}},
    {"Blackstone", 57, true, {72, 66, 76}},
    {"End stone", 57, true, {236, 238, 172}},
    {"Prismarine", 57, true, {110, 196, 176}},
    {"Mossy cobble", 57, true, {146, 176, 116}},
    {"Packed ice", 56, true, {160, 196, 244}},
    {"Blue ice", 56, true, {116, 166, 240}},
    {"Terracotta", 56, true, {174, 104, 74}},
    {"Red sandstone", 56, true, {204, 112, 48}},
    {"Emerald", 60, true, {64, 212, 112}},
    {"Redstone", 60, true, {206, 40, 34}},
    {"Copper", 60, true, {220, 128, 92}},
    {"Netherite", 60, true, {94, 84, 88}},
    {"Stone bricks", 57, true, {178, 178, 180}},
    {"Basalt", 57, true, {100, 100, 108}},
    {"Nether bricks", 57, true, {88, 42, 50}},
    {"Red nether bricks", 57, true, {140, 30, 34}},
    {"Mud bricks", 57, true, {178, 140, 106}},
    {"Purpur", 57, true, {208, 150, 212}},
    {"Dark prismarine", 57, true, {70, 140, 124}},
    {"Quartz bricks", 57, true, {246, 240, 232}},
    {"Tuff", 63, true, {120, 124, 110}},
    {"Calcite", 63, true, {236, 238, 232}},
    {"Dripstone", 63, true, {158, 128, 108}},
    {"Mycelium", 63, true, {142, 116, 150}},
    {"Moss block", 63, true, {108, 148, 60}},
    {"Podzol", 63, true, {124, 90, 48}},
    {"Quartz", 60, true, {240, 234, 226}},
    {"Honey", 60, true, {250, 176, 50}},
    {"Coal block", 60, true, {56, 54, 58}},
    {"Raw iron", 60, true, {214, 172, 142}},
    {"White concrete", 56, true, {236, 238, 238}},
    {"Lt grey concrete", 56, true, {160, 164, 164}},
    {"Dk grey concrete", 56, true, {72, 76, 80}},
    {"Black concrete", 56, true, {32, 30, 34}},
    {"Red concrete", 56, true, {172, 46, 42}},
    {"Orange concrete", 56, true, {232, 122, 32}},
    {"Yellow concrete", 56, true, {240, 200, 40}},
    {"Lime concrete", 56, true, {100, 196, 50}},
    {"Green concrete", 56, true, {80, 110, 36}},
    {"Cyan concrete", 56, true, {30, 140, 160}},
    {"Lt blue concrete", 56, true, {100, 150, 220}},
    {"Blue concrete", 56, true, {48, 60, 160}},
    {"Purple concrete", 56, true, {132, 52, 180}},
    {"Magenta concrete", 56, true, {188, 70, 180}},
    {"Pink concrete", 56, true, {236, 150, 170}},
    {"Brown concrete", 56, true, {114, 74, 44}},
    {"White bricks", 57, true, {236, 238, 238}},
    {"Lt grey bricks", 57, true, {160, 164, 164}},
    {"Dk grey bricks", 57, true, {72, 76, 80}},
    {"Black bricks", 57, true, {32, 30, 34}},
    {"Red bricks", 57, true, {172, 46, 42}},
    {"Orange bricks", 57, true, {232, 122, 32}},
    {"Yellow bricks", 57, true, {240, 200, 40}},
    {"Lime bricks", 57, true, {100, 196, 50}},
    {"Green bricks", 57, true, {80, 110, 36}},
    {"Cyan bricks", 57, true, {30, 140, 160}},
    {"Lt blue bricks", 57, true, {100, 150, 220}},
    {"Blue bricks", 57, true, {48, 60, 160}},
    {"Purple bricks", 57, true, {132, 52, 180}},
    {"Magenta bricks", 57, true, {188, 70, 180}},
    {"Pink bricks", 57, true, {236, 150, 170}},
    {"Brown bricks", 57, true, {114, 74, 44}},
    {"White crystal", 60, true, {236, 238, 238}},
    {"Lt grey crystal", 60, true, {160, 164, 164}},
    {"Dk grey crystal", 60, true, {72, 76, 80}},
    {"Black crystal", 60, true, {32, 30, 34}},
    {"Red crystal", 60, true, {172, 46, 42}},
    {"Orange crystal", 60, true, {232, 122, 32}},
    {"Yellow crystal", 60, true, {240, 200, 40}},
    {"Lime crystal", 60, true, {100, 196, 50}},
    {"Green crystal", 60, true, {80, 110, 36}},
    {"Cyan crystal", 60, true, {30, 140, 160}},
    {"Lt blue crystal", 60, true, {100, 150, 220}},
    {"Blue crystal", 60, true, {48, 60, 160}},
    {"Purple crystal", 60, true, {132, 52, 180}},
    {"Magenta crystal", 60, true, {188, 70, 180}},
    {"Pink crystal", 60, true, {236, 150, 170}},
    {"Brown crystal", 60, true, {114, 74, 44}},
    {"White powder", 63, true, {236, 238, 238}},
    {"Lt grey powder", 63, true, {160, 164, 164}},
    {"Dk grey powder", 63, true, {72, 76, 80}},
    {"Black powder", 63, true, {32, 30, 34}},
    {"Red powder", 63, true, {172, 46, 42}},
    {"Orange powder", 63, true, {232, 122, 32}},
    {"Yellow powder", 63, true, {240, 200, 40}},
    {"Lime powder", 63, true, {100, 196, 50}},
    {"Green powder", 63, true, {80, 110, 36}},
    {"Cyan powder", 63, true, {30, 140, 160}},
    {"Lt blue powder", 63, true, {100, 150, 220}},
    {"Blue powder", 63, true, {48, 60, 160}},
    {"Purple powder", 63, true, {132, 52, 180}},
    {"Magenta powder", 63, true, {188, 70, 180}},
    {"Pink powder", 63, true, {236, 150, 170}},
    {"Brown powder", 63, true, {114, 74, 44}},
    {"Pastel white bricks", 57, true, {245, 246, 246}},
    {"Pastel lt grey bricks", 57, true, {207, 209, 209}},
    {"Pastel dk grey bricks", 57, true, {163, 165, 167}},
    {"Pastel black bricks", 57, true, {143, 142, 144}},
    {"Pastel red bricks", 57, true, {213, 150, 148}},
    {"Pastel orange bricks", 57, true, {243, 188, 143}},
    {"Pastel yellow bricks", 57, true, {247, 227, 147}},
    {"Pastel lime bricks", 57, true, {177, 225, 152}},
    {"Pastel green bricks", 57, true, {167, 182, 145}},
    {"Pastel cyan bricks", 57, true, {142, 197, 207}},
    {"Pastel lt blue bricks", 57, true, {177, 202, 237}},
    {"Pastel blue bricks", 57, true, {151, 157, 207}},
    {"Pastel purple bricks", 57, true, {193, 153, 217}},
    {"Pastel magenta bricks", 57, true, {221, 162, 217}},
    {"Pastel pink bricks", 57, true, {245, 202, 212}},
    {"Pastel brown bricks", 57, true, {184, 164, 149}},
    {"Pastel white tile", 60, true, {245, 246, 246}},
    {"Pastel lt grey tile", 60, true, {207, 209, 209}},
    {"Pastel dk grey tile", 60, true, {163, 165, 167}},
    {"Pastel black tile", 60, true, {143, 142, 144}},
    {"Pastel red tile", 60, true, {213, 150, 148}},
    {"Pastel orange tile", 60, true, {243, 188, 143}},
    {"Pastel yellow tile", 60, true, {247, 227, 147}},
    {"Pastel lime tile", 60, true, {177, 225, 152}},
    {"Pastel green tile", 60, true, {167, 182, 145}},
    {"Pastel cyan tile", 60, true, {142, 197, 207}},
    {"Pastel lt blue tile", 60, true, {177, 202, 237}},
    {"Pastel blue tile", 60, true, {151, 157, 207}},
    {"Pastel purple tile", 60, true, {193, 153, 217}},
    {"Pastel magenta tile", 60, true, {221, 162, 217}},
    {"Pastel pink tile", 60, true, {245, 202, 212}},
    {"Pastel brown tile", 60, true, {184, 164, 149}},
    {"Melon", 82, false, {104, 142, 36}},
    {"Pumpkin", 83, false, {222, 132, 28}},
    {"Hay bale", 84, false, {212, 174, 40}},
    {"Cactus", 85, false, {86, 134, 50}},
    {"Barrel", 86, false, {140, 102, 58}},
    {"Jukebox", 87, false, {122, 78, 56}},
    {"Target", 88, false, {232, 216, 196}},
    {"Bone block", 89, false, {228, 222, 198}},
    {"Sponge", 90, false, {212, 204, 80}},
    {"Sculk", 91, false, {12, 40, 52}},
    {"Magma block", 92, false, {140, 60, 30}},
    {"Sea lantern", 93, false, {190, 230, 224}},
    {"Shroomlight", 94, false, {244, 164, 70}},
    {"Note block", 95, false, {138, 90, 62}},
    {"Honeycomb", 96, false, {240, 168, 40}},
    {"Crying obsidian", 97, false, {60, 30, 96}},
    {"Ancient debris", 98, false, {96, 72, 66}},
    {"Slime block", 99, false, {128, 208, 104}},
    {"Redstone lamp", 108, false, {236, 160, 70}},
    {"Crafting table", 109, false, {166, 126, 74}},
    {"Furnace", 110, false, {120, 120, 124}},
    {"Piston", 111, false, {160, 130, 90}},
    {"Dispenser", 112, false, {118, 118, 122}},
    {"Observer", 113, false, {90, 90, 94}},
    {"Smooth stone", 114, false, {170, 170, 172}},
    {"Chiseled bricks", 115, false, {130, 130, 134}},
    {"Cracked bricks", 116, false, {122, 122, 126}},
    {"End stone bricks", 117, false, {220, 224, 160}},
    {"Lodestone", 118, false, {150, 150, 158}},
    {"Respawn anchor", 119, false, {50, 24, 80}},
    {"Red mushroom block", 120, false, {196, 44, 40}},
    {"Brown mushroom block", 121, false, {150, 110, 80}},
    {"Dried kelp block", 122, false, {60, 70, 40}},
    {"Warped wart block", 123, false, {24, 140, 140}},
    {"Nether wart block", 124, false, {140, 20, 24}},
    {"Spruce planks", 125, true, {114, 84, 48}},
    {"Jungle planks", 125, true, {176, 130, 92}},
    {"Acacia planks", 125, true, {182, 96, 52}},
    {"Dark oak planks", 125, true, {76, 52, 28}},
    {"Mangrove planks", 125, true, {128, 56, 50}},
    {"Crimson planks", 125, true, {126, 58, 90}},
    {"Warped planks", 125, true, {46, 124, 120}},
    {"Bamboo planks", 125, true, {212, 188, 88}},
    {"Spruce log", 126, true, {114, 84, 48}},
    {"Jungle log", 126, true, {176, 130, 92}},
    {"Dark oak log", 126, true, {76, 52, 28}},
    {"Mangrove log", 126, true, {128, 56, 50}},
    {"Crimson stem", 126, true, {126, 58, 90}},
    {"Warped stem", 126, true, {46, 124, 120}},
    {"Acacia log", 126, true, {120, 112, 102}},
    {"Ochre froglight", 127, true, {255, 236, 150}},
    {"Verdant froglight", 127, true, {190, 250, 180}},
    {"Pearl froglight", 127, true, {240, 196, 240}},
    {"Polished granite", 60, true, {178, 122, 102}},
    {"Polished diorite", 60, true, {218, 218, 214}},
    {"Polished andesite", 60, true, {144, 148, 148}},
    {"Mud", 56, true, {70, 66, 70}},
    {"Coarse dirt", 63, true, {146, 104, 72}}};
#include "mcblocks.h"
const int MCFIRST = MORE + 130; // the first of the new blocks (Melon)
static bool isStained(int t) { return t == PINKGLASS || (t >= BLUEGLASS && t <= WHITEGLASS); }
static const int glassTint[7][3] = {{255,160,205}, {110,160,255}, {185,120,240}, {110,220,120}, {255,225,80}, {240,80,80}, {255,255,255}};
static int glassSlot(int t) { return t == PINKGLASS ? 0 : t - BLUEGLASS + 1; }
static bool isNewBlock(int t) { return (t >= NEWBLOCK && t < CORAL) || (t >= MORE && t < TYPES); }
static const NewBlock &blockInfo(int t) { return newBlocks[t >= MORE ? 37 + t - MORE : t - NEWBLOCK]; }
static bool isCute(int t) { return t >= NEWBLOCK + 16 && t < NEWBLOCK + 32 && cuteOn(); } // patterned wool
static bool isCoral(int t) { return t >= CORAL && t < CORAL + 5; } // the branching kind, grows under water
static bool isDoor(int t) { return t == DOOR || t == DOORP; }
static bool tropical = false;       // set per world before it opens
static int skyKind = 0;             // Market worlds (skyworlds.h), 0 = a normal world
// "sakura" (cherry valley world) is declared in dreamsky.h, which needs it too
static bool inNether = false;
static bool inEnd = false; // the dragon fight
const int PORTAL = PORTALID; // the same number as before, so saved portals still work       // not an item, so it is outside the block lists
static bool fancyWater = true;      // waves and sparkles. Chat: /water on or off
static u32 handColor = 0xFF87AFE6;  // the character's skin, set by main.cpp
static bool isWet(int t) { return t == WATER || t == SEAGRASS || (t >= CORAL && t < CORAL + 5); }
const int RIPE = 90; // growth needed before wheat is ready
static bool isCrop(int t) { return t >= CROP && t <= CABBAGE; } // CROP is wheat
// full blocks (new ones go at the end so old saved worlds keep their numbers)
static bool isCube(int t) { return (t > AIR && t < ROSE) || (t >= BIRCH && t <= REDWOOD) || t == FARMLAND || (t >= PLANKP && t <= LEAFP) || t == TNT || t == AMETHYST || isStained(t) || isNewBlock(t); }
static bool isTop(int t) { return t == TABLE || t == DRESSER || t == LOWTABLE || t == STOVE || t == SINK; } // things can sit on these
static int menuPage(int t) { return t >= NEWBLOCK ? 5 : t >= PLANKP ? 4 : t == DOOR || t == CHEST ? 3 : t < BED ? 0 : t < BIRCH ? 1 : t <= REDWOOD ? 3 : 2; } // blocks, home, more, woods

static int stepSound(int t) {
    if (t == STONE || t == GLASS || t == STOVE || t == SINK || t == FRIDGE || t == MICROWAVE) return STEP_STONE;
    if (t == SAND) return STEP_SAND;
    if (isNewBlock(t)) {
        int tile = blockInfo(t).tile;
        if (tile == 59 || tile == 125 || tile == 126) return STEP_WOOD;
        if (tile == 84 || tile == 90 || tile == 99) return STEP_SOFT; // hay, sponge, slime
        if (tile == 82 || tile == 83 || tile == 86 || tile == 87 || tile == 95) return STEP_WOOD;
        if (tile == 63 || blockInfo(t).rgb[2] == 255) return STEP_SAND; // gravel kinds and snow
        return tile == 56 && t >= NEWBLOCK + 16 && t < CORAL ? STEP_SOFT : STEP_STONE; // the last 16 are wool
    }
    if (t == RUG || t == BED || t == SOFA || t == ARMCHAIR) return STEP_SOFT;
    if (t == AIR || t == GRASS || t == DIRT || t == LEAF || t == LEAFP || t == FARMLAND || isCrop(t)) return STEP_GRASS;
    return STEP_WOOD; // logs, planks and the rest of the furniture
}
static int get(int x, int y, int z) {
    if (y >= H) return AIR;
    if (x < 0 || z < 0 || y < 0 || x >= W || z >= D) return STONE;
    return map[x][y][z];
}
static float rnd(int x, int z, unsigned seed) {
    unsigned n = x * 374761393u + z * 668265263u + seed * 1442695041u;
    n = (n ^ (n >> 13)) * 1274126177u;
    return ((n >> 8) & 1023) / 1023.0f;
}
static void jungleTree(int x, int z, int tall, int &vines) {
    int y = H - 1;
    while (y > 0 && !map[x][y][z]) y--;
    if ((map[x][y][z] != GRASS && map[x][y][z] != SAND) || y + tall + 2 >= H) return;
    int top = y + tall;
    for (int dx = -2; dx <= 2; dx++)
        for (int dz = -2; dz <= 2; dz++)
            for (int dy = -1; dy <= 1; dy++) {
                int px = x + dx, pz = z + dz;
                if (px < 0 || pz < 0 || px >= W || pz >= D || abs(dx) + abs(dz) > (dy == 1 ? 2 : 3)) continue;
                if (!map[px][top + dy][pz]) map[px][top + dy][pz] = LEAF;
            }
    for (int i = y + 1; i <= top; i++) map[x][i][z] = WOOD;
    for (int dx = -2; dx <= 2; dx++) // vines hang from the edge of the leaves
        for (int dz = -2; dz <= 2; dz++) {
            int px = x + dx, pz = z + dz;
            if (abs(dx) + abs(dz) != 3 || px < 0 || pz < 0 || px >= W || pz >= D || map[px][top - 1][pz] != LEAF) continue;
            int length = 1 + (int)(rnd(px, pz, 91) * 3);
            for (int k = 2; k < 2 + length && vines < 45 && !map[px][top - k][pz]; k++, vines++) map[px][top - k][pz] = VINES;
        }
}
// a lagoon: beach behind you, an island ahead and a cliff beyond it
static void generateTropical(unsigned seed) {
    for (int x = 0; x < W; x++)
        for (int z = 0; z < D; z++) {
            int gx = x / 8, gz = z / 8;
            float fx = (x % 8) / 8.0f, fz = (z % 8) / 8.0f;
            float a = rnd(gx, gz, seed) * (1 - fx) + rnd(gx + 1, gz, seed) * fx;
            float b = rnd(gx, gz + 1, seed) * (1 - fx) + rnd(gx + 1, gz + 1, seed) * fx;
            float n = a * (1 - fz) + b * fz;
            float height = 2.5f + n * 3;
            auto raise = [&](float to) { if (to > height) height = to; };
            raise(z <= 6 ? 7.4f : 7.4f - (z - 6) * 0.7f);            // beach
            int edge = x < W - 1 - x ? x : W - 1 - x;
            raise(9 - edge * 0.6f + n);                              // side shores
            float island = sqrtf((x - 26.0f) * (x - 26.0f) + (z - 28.0f) * (z - 28.0f));
            raise(10.8f - island * 0.5f);
            float cliff = sqrtf((x - 19.0f) * (x - 19.0f) + (z - 43.0f) * (z - 43.0f));
            raise(19 + n * 2 - cliff);
            raise(8.2f - sqrtf((x - 20.0f) * (x - 20.0f) + (z - 10.0f) * (z - 10.0f)) * 0.8f); // two little headlands
            raise(8.0f - sqrtf((x - 31.0f) * (x - 31.0f) + (z - 14.0f) * (z - 14.0f)) * 0.8f);
            int h = (int)height;
            for (int y = 0; y <= h && y < H; y++)
                map[x][y][z] = h <= 7 && y > h - 3 ? SAND : h >= 14 && rnd(x, z, seed + 5) < 0.45f ? STONE : y == h ? GRASS : y <= 7 ? SAND : STONE;
            for (int y = 6; y > 0 && !map[x][y][z]; y--) map[x][y][z] = WATER;
            if (h < 5 && h > 0 && rnd(x, z, seed + 31) < 0.22f) map[x][h + 1][z] = SEAGRASS;
        }
    int vines = 0;
    const int spot[10][3] = {{20, 10, 5}, {31, 14, 5}, {25, 27, 6}, {29, 30, 5}, {22, 30, 4}, {28, 25, 4}, {4, 16, 5}, {43, 18, 6}, {4, 30, 4}, {18, 42, 4}};
    for (auto &t : spot) jungleTree(t[0], t[1], t[2], vines);
    for (int x = 1; x < W - 1; x++) // bushes
        for (int z = 10; z < D - 1; z++)
            for (int y = 7; y < H - 1; y++)
                if (map[x][y][z] == GRASS && !map[x][y + 1][z] && rnd(x, z, seed + 77) < 0.18f) map[x][y + 1][z] = LEAF;
    for (int x = 2; x < W - 2; x += 5)
        for (int z = 10; z < D - 2; z += 5)
            if ((x < 8 || x > W - 9 || z > 36) && rnd(x, z, seed + 9) < 0.55f) jungleTree(x, z, 3 + (int)(rnd(x, z, seed + 10) * 3), vines);
}
// one pixel of water: smooth and soft, with one gentle moving ripple (r, g, b, alpha)
static u32 lagoonPixel(int px, int py, float time) {
    const float k = 0.3927f; // one wave per tile, so the edges match
    float h = 0.5f + 0.5f * sinf(py * k + sinf(px * k + time * 0.8f) * 0.8f + time * 1.3f);
    h *= h; // soft light crests, no dark lines
    // small soft dapples, like little ripples, with no lines
    float dab = sinf(px * k + time) * sinf(py * k * 2 - time * 1.3f);
    dab = dab > 0 ? dab * dab : 0;
    float glint = sinf((px + py) * k + time * 2.1f) * sinf((px - py * 2) * k - time * 1.6f);
    glint = glint > 0 ? glint * glint * glint * glint * glint * glint : 0; // small and bright
    u32 r = (u32)(212 + 20 * h + 23 * dab), g = (u32)(232 + 12 * h + 11 * dab), b = (u32)(242 + 8 * h + 5 * dab);
    r += (u32)((255 - r) * glint); g += (u32)((255 - g) * glint); b += (u32)((255 - b) * glint); // only the glints turn white
    return r << 24 | g << 16 | b << 8 | (u32)(92 + 14 * h + 30 * dab + 100 * glint);
}
static void animateWater(C3D_Tex *tex, float time) {
    u32 *out = (u32 *)tex->data;
    for (int y = 48; y < 64; y++)
        for (int x = 16; x < 32; x++) { // tile 13
            int m = 0;
            for (int b = 0; b < 3; b++) m |= ((x >> b) & 1) << (2 * b) | ((y >> b) & 1) << (2 * b + 1);
            out[((y / 8) * 8 + x / 8) * 64 + m] = lagoonPixel(x % 16, y % 16, time);
        }
    C3D_TexFlush(tex);
}
// 0 = meadow, 1 = lagoon. The far side of each world is the lagoon, with a smooth edge between
static float lagoonAmount(int x, int z) {
    float t = (z - (D - 21) + sinf(x * 0.3f) * 2) / 6.0f;
    return t < 0 ? 0 : t > 1 ? 1 : t;
}
// A lush cave inside a hill: glowing vines, a clear pool, moss and flowers.
// A vine with off = 1 is a glowing one.
static void lushCave(unsigned seed) {
    const int cx = W - 20, cz = 20, R = 15, F = 5; // F is the cave floor
    const float way = 0.7071f;                     // the entrance looks toward the start point
    int ground[64];
    for (int s = 0; s < 40; s++) { // remember the land along the way out before the hill goes up
        int x = cx - (int)(s * way), z = cz + (int)(s * way), y = H - 1;
        while (y > 0 && (!map[x][y][z] || !isCube(map[x][y][z]) || map[x][y][z] == LEAF || map[x][y][z] == LEAFP)) y--;
        ground[s] = y < F + 1 ? F + 1 : y;
    }
    for (int x = cx - R; x <= cx + R; x++)
        for (int z = cz - R; z <= cz + R; z++) {
            float d = sqrtf((float)((x - cx) * (x - cx) + (z - cz) * (z - cz))) / R;
            if (d >= 1) continue;
            int ceil = 8 + (int)(11 * sqrtf(1 - d * d) + rnd(x / 2, z / 2, seed + 41) * 2);
            int top = ceil + 1 + (int)(rnd(x, z, seed + 42) * 2);
            if (top > H - 2) top = H - 2;
            for (int y = 0; y <= top; y++) {
                map[x][y][z] = y == top ? GRASS : STONE;
                off[x][y][z] = 0;
            }
            if (d >= 0.85f) continue; // the wall
            for (int y = F + 1; y < ceil; y++) map[x][y][z] = AIR;
            map[x][F][z] = GRASS;
            if (d < 0.35f + rnd(x / 3, z / 3, seed + 43) * 0.35f) { // the pool
                map[x][F][z] = map[x][F - 1][z] = WATER;
                map[x][F - 2][z] = SAND;
                if (rnd(x, z, seed + 44) < 0.04f) map[x][F - 2][z] = NEWBLOCK + 8; // glowing pool floor
                else if (rnd(x, z, seed + 45) < 0.08f) map[x][F - 1][z] = SEAGRASS;
                off[x][F][z] = rnd(x, z, seed + 55) < 0.11f; // water with off = 1 has a lily pad
            } else if (rnd(x, z, seed + 46) < 0.22f)
                map[x][F + 1][z] = rnd(x, z, seed + 47) < 0.6f ? BLOOM : DAISY;
            else if (rnd(x, z, seed + 48) < 0.03f)
                map[x][F + 1][z] = LANTERN;
            if (rnd(x, z, seed + 49) < 0.45f) map[x][ceil][z] = LEAF; // moss overhead
            if (d > 0.7f && rnd(x, z, seed + 50) < 0.5f) // leafy clumps on the walls
                map[x][F + 2 + (int)(rnd(x, z, seed + 51) * 4)][z] = LEAF;
            if (rnd(x, z, seed + 52) < 0.2f) {
                int len = 2 + (int)(rnd(x, z, seed + 53) * 6);
                for (int y = ceil - 1; y >= ceil - len && y > F + 3; y--) {
                    map[x][y][z] = VINES;
                    off[x][y][z] = 1; // every cave vine is a glow berry vine
                }
            } else if (rnd(x, z, seed + 56) < 0.2f) {
                off[x][ceil - 1][z] = 3; // air with off = 3 has a pointed rock hanging in it
            }
        }
    for (int s = 6; s < 40; s++) { // the way in, with steps up to the land outside
        int f = F + (s > R - 2 ? s - (R - 2) : 0);
        bool out = f >= ground[s];
        if (out) f = ground[s];
        int x = cx - (int)(s * way), z = cz + (int)(s * way);
        for (int dx = -1; dx <= 1; dx++)
            for (int dz = -1; dz <= 1; dz++) {
                int px = x + dx, pz = z + dz;
                if (s < R - 4 && map[px][F][pz] == WATER) { map[px][F][pz] = PLANK; continue; } // a little bridge
                for (int y = 1; y <= f; y++)
                    if (!map[px][y][pz] || !isCube(map[px][y][pz])) map[px][y][pz] = STONE;
                map[px][f][pz] = GRASS;
                for (int y = f + 1; y <= f + 4 && y < H; y++) map[px][y][pz] = AIR;
            }
        if (out && s > R) break;
    }
    for (int s = 6; s <= 10; s += 2) { // candles beside the wooden dock
        int x = cx - (int)(s * way) + 2, z = cz + (int)(s * way) + 2;
        map[x][F][z] = map[x][F + 1][z] = PLANK;
        map[x][F + 2][z] = CANDLE;
        off[x][F][z] = off[x][F + 1][z] = off[x][F + 2][z] = 0;
    }
}

// lush details: mossy walls, glow vines, flowers, terraces, a waterfall, and a little hideout
static void lushDecor(unsigned seed, int cx, int cz, int kind, float wx, float wz) {
    const int R = 13, F = 4;
    for (int x = cx - R; x <= cx + R; x++)
        for (int z = cz - R; z <= cz + R; z++) {
            float d = sqrtf((float)((x - cx) * (x - cx) + (z - cz) * (z - cz))) / R;
            if (d >= 0.93f) continue;
            float back = -((x - cx) * wx + (z - cz) * wz), side = (z - cz) * wx - (x - cx) * wz;
            if (d >= 0.82f) { // the wall: moss, pink blossoms, and purple rock in the crystal cave
                for (int y = F + 1; y < H - 3; y++) {
                    float r = rnd(x * 7 + y, z * 5 + y, seed + 71);
                    if (map[x][y][z] != STONE) continue;
                    if (kind == 0 && r < 0.18f) map[x][y][z] = NEWBLOCK + 34;
                    else if (r < 0.45f) map[x][y][z] = r < 0.23f ? GRASS : LEAF;
                    else if (r > 0.95f) map[x][y][z] = LEAFP;
                }
                continue;
            }
            int ceil = F + 1;
            while (ceil < H - 1 && map[x][ceil + 1][z] != STONE && map[x][ceil + 1][z] != GRASS) ceil++;
            ceil++;
            if (back > 5 && fabsf(side - 4) < 1.6f) { // waterfall from the roof into a small pool
                for (int y = F - 1; y < ceil; y++) { map[x][y][z] = WATER; off[x][y][z] = 0; }
                continue;
            }
            float r = rnd(x, z, seed + 72);
            if (map[x][F][z] != WATER) {
                int step = back > 5 ? (int)((back - 5) / 1.5f) + 1 : 0; // mossy terraces at the back
                if (step > 3) step = 3;
                for (int y = F; y <= F + step; y++) { map[x][y][z] = y == F + step ? GRASS : STONE; off[x][y][z] = 0; }
                int top = F + step + 1;
                if (!map[x][top][z])
                    map[x][top][z] = r < 0.10f ? BLOOM : r < 0.14f ? ROSE : r < 0.17f ? DAISY : r < 0.20f ? LEAF : r < 0.22f ? LANTERN : AIR;
            }
            if (rnd(x, z, seed + 73) < 0.22f) { // long glow vines
                int len = 2 + (int)(rnd(x, z, seed + 74) * 5);
                for (int y = ceil - 1; y >= ceil - len && y > F + 4; y--)
                    if (!map[x][y][z] || map[x][y][z] == VINES) { map[x][y][z] = VINES; off[x][y][z] = 1; }
            }
            if (kind == 1 && back > 3 && side > -7 && side < -1 && back < 10) { // wooden hideout on a deck
                for (int y = F + 1; y <= F + 6; y++) { map[x][y][z] = y < F + 3 ? STONE : y == F + 3 ? PLANK : AIR; off[x][y][z] = 0; }
                if (back >= 8.6f) map[x][F + 4][z] = map[x][F + 5][z] = PLANK; // back wall
            }
        }
    if (kind == 1) { // furniture
        const int item[5][3] = {{7, -5, BED}, {7, -3, TABLE}, {8, -2, CHEST}, {8, -4, SHELF}, {5, -6, LANTERN}};
        for (auto &i : item) {
            int x = cx + (int)lroundf(-wx * i[0] - wz * i[1]), z = cz + (int)lroundf(-wz * i[0] + wx * i[1]);
            map[x][F + 4][z] = i[2];
        }
    }
}

// A cave inside its own hill, with a tunnel that opens toward the middle of the world.
// kind 0: crystal cave with colorful pillars, kind 1: a glowing underground lake
static void themeCave(unsigned seed, int cx, int cz, int kind) {
    const int R = 13, F = 4; // F is the cave floor
    float wx = W / 2 - cx, wz = D / 2 - cz, len = sqrtf(wx * wx + wz * wz);
    wx /= len; wz /= len;
    int ground[32];
    for (int s = 0; s < 32; s++) { // the land along the way out, before the hill goes up
        int x = cx + (int)(wx * s), z = cz + (int)(wz * s), y = H - 1;
        while (y > 0 && (!map[x][y][z] || !isCube(map[x][y][z]) || map[x][y][z] == LEAF || map[x][y][z] == LEAFP || map[x][y][z] == WOOD || map[x][y][z] == LOGP)) y--;
        ground[s] = y < F + 1 ? F + 1 : y;
    }
    for (int x = cx - R; x <= cx + R; x++)
        for (int z = cz - R; z <= cz + R; z++) {
            float d = sqrtf((float)((x - cx) * (x - cx) + (z - cz) * (z - cz))) / R;
            if (d >= 1) continue;
            float dome = sqrtf(1 - d * d);
            int ceil = 8 + (int)(8 * dome + rnd(x / 2, z / 2, seed + 61) * 2);
            int top = ceil + 1 + (int)(rnd(x, z, seed + 62) * 2);
            if (top > H - 2) top = H - 2;
            for (int y = 0; y < H; y++) { // this also clears any tree standing here
                map[x][y][z] = y > top ? AIR : y == top ? GRASS : STONE;
                off[x][y][z] = 0;
            }
            if (d >= 0.82f) continue; // the wall
            for (int y = F + 1; y < ceil; y++) map[x][y][z] = AIR;
            float roll = rnd(x, z, seed + 63);
            int color = NEWBLOCK + 32 + (int)(rnd(x / 3, z / 3, seed + 64) * 4.99f);
            if (kind == 1 && d < 0.5f + rnd(x / 3, z / 3, seed + 65) * 0.2f) { // the lake
                map[x][F][z] = map[x][F - 1][z] = WATER;
                map[x][F - 2][z] = roll < 0.07f ? NEWBLOCK + 8 : SAND;
                if (roll > 0.92f) map[x][F - 1][z] = SEAGRASS;
            } else if (kind == 0 && roll < 0.09f && d > 0.25f) { // crystal pillar with a glass tip
                int tall = 1 + (int)(rnd(x, z, seed + 66) * 4);
                for (int k = 1; k <= tall; k++) map[x][F + k][z] = color;
                map[x][F + tall + 1][z] = GLASS;
            } else if (roll > 0.975f) map[x][F + 1][z] = LANTERN;
            float over = rnd(x, z, seed + 67);
            if (over < (kind ? 0.16f : 0.08f)) off[x][ceil - 1][z] = 3; // pointed rock
            else if (kind == 0 && over > 0.90f) { // crystals hanging from the roof
                map[x][ceil - 1][z] = color;
                if (over > 0.96f) map[x][ceil - 2][z] = GLASS;
            } else if (kind == 1 && over > 0.85f)
                for (int y = ceil - 1; y > ceil - 5 && y > F + 3; y--) { map[x][y][z] = VINES; off[x][y][z] = 1; }
        }
    lushDecor(seed, cx, cz, kind, wx, wz);
    for (int s = 3; s < 32; s++) { // the way in: a walkway, then steps up or down to the land outside
        int want = s > R - 3 ? F + s - (R - 3) : F;
        bool out = s > R && want >= ground[s];
        int f = want > ground[s] && s > R - 3 ? ground[s] : want;
        int x = cx + (int)(wx * s), z = cz + (int)(wz * s);
        for (int dx = -1; dx <= 1; dx++)
            for (int dz = -1; dz <= 1; dz++) {
                int px = x + dx, pz = z + dz;
                if (map[px][F][pz] == WATER && s < R - 3) { map[px][F][pz] = PLANK; continue; }
                for (int y = 1; y <= f; y++)
                    if (!map[px][y][pz] || !isCube(map[px][y][pz])) map[px][y][pz] = STONE;
                map[px][f][pz] = s > R ? GRASS : STONE;
                for (int y = f + 1; y <= f + 4 && y < H; y++) { map[px][y][pz] = AIR; off[px][y][pz] = 0; }
            }
        if (out) break;
    }
}

// Sakura valley: a river running toward the golden sun, grassy banks and cherry trees
static float riverMiddle(int x) { return D / 2 + sinf(x * 0.11f) * 5 - sinf(W / 2 * 0.11f) * 5; }
// Autumn forest: the far bank of the river. "off" remembers the colors, so they are saved with the world:
// grass with off = 1 is autumn ground, leaves with off = 2, 3, 4 are red, orange, yellow
// With px and pz (the /autumn command) it changes the land around that spot instead
static void autumnForest(unsigned seed, float px = -1, float pz = -1) {
    auto autumnSide = [&](int x, int z) {
        if (px < 0) return z < riverMiddle(x) - 7;
        return (x - px) * (x - px) + (z - pz) * (z - pz) < 32 * 32;
    };
    if (px >= 0) // trees and flowers that are already there change too
        for (int x = 0; x < W; x++)
            for (int z = 0; z < D; z++)
                for (int y = 0; y < H; y++) {
                    if (!autumnSide(x, z)) continue;
                    Block &b = map[x][y][z];
                    if (b == LEAF || b == LEAFP) { b = LEAF; off[x][y][z] = 2 + (int)(rnd(x / 6, z / 6, seed + 66) * 2.99f); }
                    else if (b == LOGP) b = WOOD;
                    else if (b == BLOOM) b = AIR;
                }
    for (int x = 0; x < W; x++) // orange ground
        for (int z = 0; z < D; z++)
            for (int y = 0; y < H; y++)
                if (autumnSide(x, z) && map[x][y][z] == GRASS) off[x][y][z] = 1;
    for (int x = 4; x < W - 4; x += 8)
        for (int z = 4; z < D - 4; z += 8) {
            if (rnd(x, z, seed + 61) < 0.2f) continue;
            const int tx = x + (int)(rnd(x, z, seed + 62) * 3) - 1, tz = z + (int)(rnd(x, z, seed + 63) * 3) - 1;
            if (!autumnSide(tx, tz + 2)) continue;
            if (px >= 0 && fabsf(tx - px) < 6 && fabsf(tz - pz) < 6) continue; // not on top of you
            int y = H - 1;
            while (y > 0 && !map[tx][y][tz]) y--;
            const int tall = 4 + (int)(rnd(x, z, seed + 64) * 2);
            if (map[tx][y][tz] != GRASS || y + tall + 3 >= H) continue;
            const int color = 2 + (int)(rnd(x, z, seed + 65) * 2.99f);
            for (int dx = -3; dx <= 3; dx++) // a big round top
                for (int dz = -3; dz <= 3; dz++)
                    for (int dy = -1; dy <= 2; dy++) {
                        const int cx = tx + dx, cy = y + tall + dy, cz = tz + dz;
                        if (dx * dx + dz * dz + dy * dy * 3 > 8 || cx < 0 || cx >= W || cz < 0 || cz >= D || map[cx][cy][cz]) continue;
                        map[cx][cy][cz] = LEAF;
                        off[cx][cy][cz] = color;
                    }
            for (int i = 1; i <= tall; i++) { map[tx][y + i][tz] = WOOD; off[tx][y + i][tz] = 0; }
        }
}
// Lavender fields: the east part of your side of the river (or around you with /lavender).
// flowers with off = 5 are lavender, leaves with off = 5 are purple
static void lavenderFields(unsigned seed, float px = -1, float pz = -1) {
    auto inside = [&](int x, int z) {
        if (px < 0) return x >= 70 && z > riverMiddle(x) + 7;
        return (x - px) * (x - px) + (z - pz) * (z - pz) < 24 * 24;
    };
    for (int x = 4; x < W - 4; x += 10) // a few purple trees
        for (int z = 4; z < D - 4; z += 10) {
            const int tx = x + (int)(rnd(x, z, seed + 72) * 3) - 1, tz = z + (int)(rnd(x, z, seed + 73) * 3) - 1;
            if (rnd(x, z, seed + 71) < 0.45f || !inside(tx, tz)) continue;
            if (px >= 0 && fabsf(tx - px) < 6 && fabsf(tz - pz) < 6) continue; // not on top of you
            int y = H - 1;
            while (y > 0 && !map[tx][y][tz]) y--;
            if (map[tx][y][tz] != GRASS || y + 8 >= H) continue;
            for (int dx = -3; dx <= 3; dx++)
                for (int dz = -3; dz <= 3; dz++)
                    for (int dy = -1; dy <= 2; dy++) {
                        const int cx = tx + dx, cy = y + 5 + dy, cz = tz + dz;
                        if (dx * dx + dz * dz + dy * dy * 3 > 8 || cx < 0 || cx >= W || cz < 0 || cz >= D || map[cx][cy][cz]) continue;
                        map[cx][cy][cz] = LEAF;
                        off[cx][cy][cz] = 5;
                    }
            for (int i = 1; i <= 5; i++) { map[tx][y + i][tz] = WOOD; off[tx][y + i][tz] = 0; }
        }
    for (int x = 0; x < W; x++) // lots of lavender, in wavy rows
        for (int z = 0; z < D; z++) {
            if (!inside(x, z) || ((z + (int)(sinf(x * 0.25f) * 3) + 300) % 4) == 0) continue;
            if (rnd(x, z, seed + 74) > 0.45f) continue;
            int y = H - 2;
            while (y > 0 && !map[x][y][z]) y--;
            if (map[x][y][z] == BLOOM) y--;
            if (y < 0 || map[x][y][z] != GRASS) continue;
            off[x][y][z] = 0; // green grass under them
            map[x][y + 1][z] = BLOOM;
            off[x][y + 1][z] = 5;
        }
}
static void generateSakura(unsigned seed) {
    for (int x = 0; x < W; x++)
        for (int z = 0; z < D; z++) {
            int gx = x / 8, gz = z / 8;
            float fx = (x % 8) / 8.0f, fz = (z % 8) / 8.0f;
            float a = rnd(gx, gz, seed) * (1 - fx) + rnd(gx + 1, gz, seed) * fx;
            float b = rnd(gx, gz + 1, seed) * (1 - fx) + rnd(gx + 1, gz + 1, seed) * fx;
            float n = a * (1 - fz) + b * fz;
            float from = fabsf(z - riverMiddle(x)), half = 4.5f + sinf(x * 0.17f) * 1.5f;
            bool river = from < half, shore = !river && from < half + 2;
            float back = from - half - 2, rise = back < 12 ? back / 12 : 1; // low banks, hills farther back
            int h = river ? (from < half - 2 ? 3 : 4) : shore ? 6 : 7 + (int)(rise * rise * (n * 4 + 0.5f));
            if (h > 13) h = 13;
            for (int y = 0; y <= h; y++)
                map[x][y][z] = (river || shore) && y > h - 3 ? SAND : y == h ? GRASS : y > h - 3 ? DIRT : STONE;
            for (int y = 6; y > h; y--) map[x][y][z] = WATER;
        }
    for (int x = 5; x < W - 4; x += 11) // a few scattered trees
        for (int z = 5; z < D - 4; z += 11) {
            if (rnd(x, z, seed + 7) < 0.5f) continue;
            int tx = x + (int)(rnd(x, z, seed + 8) * 3) - 1, tz = z + (int)(rnd(x, z, seed + 9) * 3) - 1;
            if (fabsf(tz - riverMiddle(tx)) < 9 || tz < riverMiddle(tx) || tx >= 68) continue; // keep the river and spawn open. the far bank is autumn
            int y = H - 1;
            while (y > 0 && !map[tx][y][tz]) y--;
            if (map[tx][y][tz] != GRASS || y + 7 >= H) continue;
            for (int dx = -2; dx <= 2; dx++)
                for (int dz = -2; dz <= 2; dz++)
                    for (int dy = 3; dy <= 6; dy++) {
                        int edge = abs(dx) + abs(dz);
                        if ((dy == 6 && edge > 2) || (dy != 4 && edge == 4) || map[tx + dx][y + dy][tz + dz]) continue;
                        map[tx + dx][y + dy][tz + dz] = LEAFP;
                    }
            for (int i = 1; i <= 4; i++) map[tx][y + i][tz] = LOGP;
        }
    for (int x = 0; x < W; x++) // pink flowers on the banks
        for (int z = 0; z < D; z++) {
            if (rnd(x, z, seed + 23) > 0.04f) continue;
            int y = H - 2;
            while (y > 0 && !map[x][y][z]) y--;
            if (map[x][y][z] == GRASS && z > riverMiddle(x)) map[x][y + 1][z] = BLOOM;
        }
    autumnForest(seed);
    lavenderFields(seed);
}

#include "skyworlds.h"
static void generate(unsigned seed) {
    memset(map, 0, sizeof(map));
    memset(off, 0, sizeof(off)); // cleared here, so the marks the cave makes are kept
    if (skyKind) { generateSky(seed); return; }
    if (tropical) { generateTropical(seed); return; }
    if (sakura) { generateSakura(seed); return; }
    for (int x = 0; x < W; x++)
        for (int z = 0; z < D; z++) {
            int gx = x / 8, gz = z / 8;
            float fx = (x % 8) / 8.0f, fz = (z % 8) / 8.0f;
            float a = rnd(gx, gz, seed) * (1 - fx) + rnd(gx + 1, gz, seed) * fx;
            float b = rnd(gx, gz + 1, seed) * (1 - fx) + rnd(gx + 1, gz + 1, seed) * fx;
            float n = a * (1 - fz) + b * fz;
            float height = 4 + n * 8;
            float t = lagoonAmount(x, z);
            if (t > 0) { // lagoon biome: shallow sea with a sandy island
                float sea = 2.5f + n * 2.5f;
                float island = 9.5f - sqrtf((x - W / 2.0f) * (x - W / 2.0f) + (z - (D - 9.0f)) * (z - (D - 9.0f))) * 0.55f;
                if (island > sea) sea = island;
                height += (sea - height) * t;
            }
            int h = (int)height;
            bool beach = h <= 6 || (t > 0.5f && h <= 8);
            for (int y = 0; y <= h; y++) map[x][y][z] = beach && y > h - 3 ? SAND : y == h ? GRASS : y > h - 3 ? DIRT : STONE;
        }
    for (int x = 3; x < W - 3; x += 7)
        for (int z = 3; z < D - 3; z += 7) {
            if (rnd(x, z, seed + 7) < 0.5f) continue;
            {
                int top = H - 1;
                while (top > 0 && !map[x][top][z]) top--;
                if (map[x][top][z] == SAND) continue; // no trees on beaches
            }
            if (abs(x - W / 2) < 5 && abs(z - D / 2) < 5) continue; // keep spawn clear
            int y = H - 1;
            while (y > 0 && !map[x][y][z]) y--;
            for (int dx = -2; dx <= 2; dx++)
                for (int dz = -2; dz <= 2; dz++)
                    for (int dy = 3; dy <= 5; dy++)
                        if (dy < 5 || (dx * dx <= 1 && dz * dz <= 1)) map[x + dx][y + dy][z + dz] = x < W * 3 / 8 ? LEAFP : LEAF;
            for (int i = 1; i <= 4; i++) map[x][y + i][z] = x < W * 3 / 8 ? LOGP : WOOD;
        }
    for (int x = 0; x < W; x++)
        for (int z = 0; z < D; z++) {
            if (rnd(x, z, seed + 23) > (x < W * 3 / 8 ? 0.12f : 0.04f)) continue;
            int y = H - 2;
            while (y > 0 && !map[x][y][z]) y--;
            if (map[x][y][z] == GRASS) map[x][y + 1][z] = x < W * 3 / 8 ? BLOOM : rnd(x, z, seed + 24) < 0.5f ? ROSE : DAISY;
        }
    for (int x = 0; x < W; x++) // lakes fill the low ground
        for (int z = 0; z < D; z++)
            for (int y = 6; y > 0 && !map[x][y][z]; y--) map[x][y][z] = WATER;
    for (int x = 0; x < W; x++) // lagoon seagrass grows on the sea floor
        for (int z = 0; z < D; z++)
            for (int y = 1; y < 5; y++)
                if (lagoonAmount(x, z) > 0.5f && map[x][y][z] == SAND && map[x][y + 1][z] == WATER && rnd(x, z, seed + 31) < 0.2f)
                    map[x][y + 1][z] = SEAGRASS;
    int vines = 0; // tall jungle trees on the island and the shores
    const int spot[6][2] = {{22, 38}, {27, 41}, {24, 43}, {5, 36}, {42, 34}, {20, 40}};
    for (auto &p : spot) jungleTree(p[0] + (W - 48) / 2, p[1] + D - 48, 4 + (int)(rnd(p[0], p[1], seed + 10) * 2), vines);
    lushCave(seed);
    themeCave(seed, 20, 20, 0); // crystals
    themeCave(seed, 18, 68, 1); // glowing lake
}

struct Hit { int block, side; float dist; int cell[3], prev[3]; };

static Hit trace(const float *o, const float *d, float maxDist) {
    Hit r = {AIR, 0, maxDist, {0, 0, 0}, {0, 0, 0}};
    int c[3], step[3];
    float next[3], delta[3];
    for (int i = 0; i < 3; i++) {
        c[i] = (int)floorf(o[i]);
        step[i] = d[i] < 0 ? -1 : 1;
        delta[i] = d[i] == 0 ? 1e9f : fabsf(1.0f / d[i]);
        next[i] = (d[i] < 0 ? o[i] - c[i] : c[i] + 1 - o[i]) * delta[i];
    }
    while (true) {
        int i = next[0] < next[1] ? (next[0] < next[2] ? 0 : 2) : (next[1] < next[2] ? 1 : 2);
        if (next[i] > maxDist) return r;
        memcpy(r.prev, c, sizeof(c));
        c[i] += step[i];
        if (c[0] < 0 || c[2] < 0 || c[1] < 0 || c[0] >= W || c[2] >= D) return r;
        int found = get(c[0], c[1], c[2]);
        if (found && found != WATER) {
            r.block = map[c[0]][c[1]][c[2]];
            r.side = i;
            r.dist = next[i];
            memcpy(r.cell, c, sizeof(c));
            return r;
        }
        next[i] += delta[i];
    }
}

#include "build.h"
static bool blocked(float x, float y, float z) {
    for (float dx = -0.25f; dx < 0.3f; dx += 0.5f)
        for (float dz = -0.25f; dz < 0.3f; dz += 0.5f)
            for (float dy = 0; dy < 1.8f; dy += 0.85f)
                {
                    int b = get((int)floorf(x + dx), (int)floorf(y + dy), (int)floorf(z + dz));
                    if (isCube(b)) return true;
                    if (b == RUG && (inStair(x + dx, y + dy, z + dz) || inPane(x + dx, y + dy, z + dz))) return true;
                    if (b == RUG && off[(int)floorf(x + dx)][(int)floorf(y + dy)][(int)floorf(z + dz)] == 30) return true; // anvil
                    if (b == FENCEP) return true;
                    if (isDoor(b) && !off[(int)floorf(x + dx)][(int)floorf(y + dy)][(int)floorf(z + dz)]) return true; // closed door
                }
    return false;
}

static bool solidAt(int x, int y, int z) { int b = get(x, y, z); return isCube(b); }

static bool isSeat(int t) { return t == CHAIR || t == STOOL || t == SOFA || t == ARMCHAIR || t == ROCKER; }
static bool isSwitch(int t) { return t == LANTERN || t == CANDLE || t == TV; }
// furniture turns its back to the nearest wall
static int facing(int x, int y, int z) {
    return solidAt(x, y, z - 1) ? 0 : solidAt(x - 1, y, z) ? 1 : solidAt(x, y, z + 1) ? 2 : solidAt(x + 1, y, z) ? 3 : 0;
}

// a bed is two blocks. off holds which half this is and which way the head is (0 +z, 1 +x, 2 -z, 3 -x)
static const int bedDx[4] = {0, 1, 0, -1}, bedDz[4] = {1, 0, -1, 0};
static void removeBed(int x, int y, int z) { // both halves
    const int o = off[x][y][z];
    if (o) {
        const int d = (o - 1) & 3, s = o > 4 ? -1 : 1, ox = x + s * bedDx[d], oz = z + s * bedDz[d];
        if (get(ox, y, oz) == BED) map[ox][y][oz] = AIR, off[ox][y][oz] = 0;
    }
    map[x][y][z] = AIR;
    off[x][y][z] = 0;
}
static bool bedRoom(int x, int y, int z) { return x >= 0 && z >= 0 && x < W && z < D && !map[x][y][z] && solidAt(x, y - 1, z); }
// old one-block beds (and ones in village houses) grow a second half where there is room
static void growBeds() {
    for (int x = 0; x < W; x++)
        for (int y = 1; y < H; y++)
            for (int z = 0; z < D; z++) {
                if (map[x][y][z] != BED || off[x][y][z]) continue;
                const int first = (facing(x, y, z) + 2) & 3; // pillow toward the wall
                for (int k = 0; k < 4; k++) {
                    const int d = (first + k) & 3, fx = x - bedDx[d], fz = z - bedDz[d];
                    if (!bedRoom(fx, y, fz)) continue;
                    map[fx][y][fz] = BED;
                    off[fx][y][fz] = 1 + d;
                    off[x][y][z] = 5 + d;
                    break;
                }
            }
}

// where each thing is allowed to be placed
static bool supported(int t, int x, int y, int z) {
    bool floor = solidAt(x, y - 1, z), top = isTop(get(x, y - 1, z));
    bool wall = solidAt(x - 1, y, z) || solidAt(x + 1, y, z) || solidAt(x, y, z - 1) || solidAt(x, y, z + 1);
    bool above = solidAt(x, y + 1, z);
    if (t == PAINTING || t == CURTAIN) return wall;
    if (t == SHELF) return wall || floor;
    if (t == VINES) return wall || above || get(x, y + 1, z) == VINES;
    if (t == LANTERN) return floor || top || above;
    if (t == CANDLE || t == POT || t == TV || t == MICROWAVE) return floor || top;
    if (isDoor(t)) return floor && y + 1 < H && !get(x, y + 1, z); // two blocks tall
    if (t == TORCH || t >= BED) return floor;
    return get(x, y - 1, z) == GRASS || get(x, y - 1, z) == DIRT; // flowers
}

struct Vtx { float x, y, z, u, v; u8 r, g, b, a; };

// grass top, grass side, dirt (from the user's pictures)
static const u32 art[3][256] = {
{0x73B74A,0x77B64D,0x72B44A,0x65A73D,0x65A73D,0x70AF46,0x609F36,0x6EAD44,0x80BF56,0x75B74D,0x69AB41,0x68A73E,0x6AA940,0x62A138,0x529128,0x71B047,
0x76B84E,0x72B148,0x8BB859,0x81AE4F,0x84B051,0x5F9E35,0x69A83F,0x64A33A,0x5F9E35,0x93C262,0x90C05D,0x74B34B,0x63A63C,0x6CAB42,0x69A83F,0x6DAF45,
0x8DBF5E,0xA5D474,0x9CCB6B,0x63A53B,0x68AA40,0x69A83F,0x71B047,0x71B047,0x74B34A,0x7EC056,0x94C061,0x97C668,0x65A73D,0x58972E,0x62A138,0xA6CF73,
0x52952C,0x65A73D,0x67A93F,0x76B84E,0x70B248,0x78B74E,0x5D9C33,0x59982F,0x66A53C,0x63A239,0x6AA941,0x76B74F,0x6FAE45,0x6BAA41,0x70AF46,0x5C9E34,
0x82C659,0x64A33A,0x99C667,0x60A437,0x97C465,0x98C767,0x729F40,0x98C767,0xA7D276,0x55942B,0x62A139,0x91C062,0x97C465,0x5F9E35,0x6AA940,0x71B047,
0x79BD50,0x75B44B,0x56982E,0x95BC5F,0x5EA137,0x73B64C,0x76B44F,0x87B656,0x64A93F,0x75B44B,0x66A83C,0x64A33B,0x57962D,0x66A83E,0x6EAD44,0x76B54C,
0x5C9E32,0x87B354,0x90C05D,0x70AF46,0x74B149,0x64A33A,0x6CAB42,0x5EA036,0x65A43B,0x65A73B,0x9FCE6E,0x96C565,0x71B349,0x93BE62,0x7AB950,0x7CA94A,
0x6FB145,0x6BAA41,0x87B354,0x6CAB43,0x71B048,0x5C9B32,0x88C75F,0x63A23A,0x7AB951,0x98C767,0x66A53C,0x609F36,0x71B349,0x8AB959,0x5EA137,0x96C364,
0x60A236,0x8AB355,0xA0CD6E,0x96C565,0x99C667,0x60A339,0x98C568,0x88B759,0xA1CE6F,0x94C162,0x63A43C,0x73B249,0x66A83E,0x7BAA4A,0x5EA137,0x5D9C33,
0x77B94D,0x60A339,0xA1D070,0x6BAC44,0x6BAD43,0x82B151,0x95C562,0x5D9E36,0x64A63C,0x72B148,0x74B34A,0x8AC960,0x6EB046,0x9ECD6D,0x6EB147,0x61A037,
0x7BBD51,0x88B855,0x75B74D,0x92BB5D,0x61A43A,0xA3D071,0x6DB046,0x7FAC4D,0xAAD77A,0x5A9930,0x87C65D,0x64A33A,0x70AF46,0x66A93F,0x68A53D,0x72B148,
0x66A83E,0x97C465,0x65A73B,0x8FBC5D,0x78B74E,0x65A43B,0x74B34A,0x69A83F,0x77B64D,0x73B249,0x6DAC43,0x5C9B32,0x5EA036,0x5EA036,0x5C9E34,0x6EAD44,
0xA6D877,0x76B84E,0x61A337,0x70AA44,0x7AB950,0x73B249,0x66A53C,0x5B9A32,0x438219,0x72B148,0x6CA941,0x5E9D34,0x85B454,0x91BE5F,0x5E9B34,0x69A83F,
0xA1D372,0x94C162,0x57962D,0x56952C,0x5F9E35,0x61A037,0x62A138,0xAFDE7E,0x89B858,0xB2E181,0x94C162,0x7DBC53,0x7FC157,0x67A93F,0x94C061,0x9BCA6A,
0x92C05D,0x8AB959,0x69A83F,0x5B9E34,0xA0CC6D,0x94C461,0x75B44B,0x6FB248,0x62A138,0x76B54C,0x77B64D,0x69A83F,0x98C067,0x88B556,0x68A73E,0x8FBB5C,
0x65A93A,0x77B64D,0x69A83F,0x508F26,0x86C55C,0x79B84F,0x76B34C,0xA6D376,0x6CAF45,0xACD77B,0x5B9D33,0x62A138,0x65A43B,0x71B047,0x68A73E,0x80BF56},
{0x75B44B,0x77B64D,0x74B34A,0x67A63D,0x67A63D,0x70AF46,0x609F36,0x6DAC43,0x7FBE55,0x77B64D,0x6BAA41,0x68A73E,0x6AA940,0x62A138,0x519027,0x6EAD44,
0x76B54C,0x6DAC43,0x8AB959,0x81B050,0x83B252,0x593D28,0x69A83F,0x63A239,0x609F36,0x93C262,0x90BF5F,0x74B34A,0x62A138,0x6DAC43,0x68A73E,0x6CAB42,
0x8DBC5C,0x593D28,0x9CCB6B,0x65A43B,0x6AA940,0x593D28,0x71B047,0x593D28,0x75B44B,0x80BF56,0x92C161,0x97C666,0x593D28,0x58972E,0x61A037,0x593D28,
0x593D28,0x6C6C6C,0x593D28,0x593D28,0x72B148,0x593D28,0x593D28,0x593D28,0x609F36,0x593D28,0x6EAD44,0x593D28,0x79563A,0x593D28,0x593D28,0x79563A,
0x976C4A,0x79563A,0x976C4A,0xB9855D,0x593D28,0x976C4A,0x79563A,0x79563A,0x593D28,0x593D28,0x593D28,0x6C6C6C,0x79563A,0x976C4A,0x593D28,0x79563A,
0x79563A,0x593D28,0x976C4A,0x976C4A,0x79563A,0x976C4A,0x593D28,0x593D28,0x593D28,0x79563A,0x79563A,0x593D28,0x79563A,0x79563A,0x79563A,0xB9855D,
0xB9855D,0x79563A,0x79563A,0x79563A,0x878787,0x79563A,0x79563A,0xB9855D,0xB9855D,0x79563A,0xB9855D,0xB9855D,0x79563A,0x976C4A,0x79563A,0x976C4A,
0x79563A,0x79563A,0xB9855D,0xB9855D,0x976C4A,0x976C4A,0x79563A,0x79563A,0x976C4A,0x593D28,0x976C4A,0x976C4A,0x79563A,0x79563A,0x976C4A,0x976C4A,
0x976C4A,0x79563A,0x79563A,0x976C4A,0x79563A,0x976C4A,0x79563A,0x593D28,0x79563A,0x976C4A,0x976C4A,0x79563A,0x79563A,0x79563A,0x593D28,0x79563A,
0x79563A,0x976C4A,0x593D28,0x79563A,0x79563A,0x593D28,0x593D28,0x79563A,0x79563A,0x79563A,0x79563A,0x79563A,0xB9855D,0xB9855D,0x79563A,0x976C4A,
0x79563A,0x976C4A,0x79563A,0xB9855D,0xB9855D,0x79563A,0xB9855D,0x976C4A,0x593D28,0xB9855D,0xB9855D,0x593D28,0x976C4A,0x976C4A,0x878787,0x79563A,
0x976C4A,0x79563A,0x79563A,0x976C4A,0x976C4A,0xB9855D,0x79563A,0x976C4A,0x6C6C6C,0x976C4A,0x976C4A,0x79563A,0x593D28,0x976C4A,0x79563A,0x593D28,
0x79563A,0x593D28,0x976C4A,0x79563A,0x976C4A,0x976C4A,0xB9855D,0x79563A,0x79563A,0x79563A,0x79563A,0x79563A,0x79563A,0x79563A,0xB9855D,0xB9855D,
0x79563A,0x976C4A,0x79563A,0x79563A,0x745843,0x79563A,0x976C4A,0x976C4A,0x79563A,0x593D28,0xB9855D,0x593D28,0x79563A,0xB9855D,0x976C4A,0x976C4A,
0x976C4A,0x79563A,0x593D28,0xB9855D,0x79563A,0x593D28,0x79563A,0x593D28,0xB9855D,0xB9855D,0x79563A,0x976C4A,0x79563A,0x79563A,0x976C4A,0x976C4A,
0x976C4A,0x79563A,0xB9855D,0x976C4A,0x976C4A,0x79563A,0x878787,0x79563A,0x976C4A,0x976C4A,0x79563A,0x79563A,0x976C4A,0x976C4A,0x79563A,0x593D28},
{0xC18759,0x956C4C,0x986C49,0x79563A,0x79563A,0xBC865A,0x966B4B,0x946D4E,0x7A553A,0x79553B,0x593E2B,0x7A5538,0x77553A,0xBA875C,0x78543C,0xBD8556,
0x775235,0x996E4C,0x573D2C,0x775235,0x79543A,0x936744,0x86878B,0x593825,0x73533A,0xBB885B,0x9A6E4B,0x79563A,0x7A583F,0x996D48,0x544035,0x5A3D2D,
0xBD8759,0x79553B,0x7C5538,0x573D2E,0xBB865A,0x77573E,0x795535,0x7D5639,0xBC865A,0x775539,0x79563A,0x79563A,0x583D2A,0x573B26,0xBD8758,0x755338,
0x986A46,0x676E74,0xBC855C,0x78543A,0x976C49,0x583D28,0x78543A,0xC18A61,0x956A48,0x996C4B,0x79563A,0x9B6B45,0x7B563B,0xBA8456,0x9B6F4C,0x765238,
0x976B46,0x7B573D,0x976C49,0xBD8457,0x583D2A,0x976B48,0x79563A,0x79563A,0x956E47,0x583D2C,0x7A5538,0x696C71,0x795437,0x976C49,0x573C2B,0x765337,
0x775438,0x5A3E28,0x976C49,0x906845,0x7B5639,0x9A6C48,0x573D26,0x563D27,0x593E2D,0x7A553A,0x76563F,0x5B3C27,0x765337,0x78563A,0x764E34,0xBB8257,
0xBF8659,0x59402A,0x77553A,0x7D5436,0x84878C,0x795638,0x785539,0xBE8657,0xBB845B,0x77553C,0xBA855B,0xBA855B,0x77553A,0x986D4B,0x7A563C,0x966B4B,
0xB58966,0x795940,0xBB8559,0xB88357,0x986D4B,0x986C49,0x79563A,0x775238,0x986D4B,0x583E2D,0x986D4A,0x986D4D,0x7A573B,0x7A573B,0x976743,0x976B48,
0x976B48,0x77573E,0x785539,0x946845,0x79563A,0x9C7049,0x7B5437,0x5A3F2C,0x7B573D,0x976C4A,0x986C49,0x79563A,0x79573C,0x77553A,0x573C2B,0x775235,
0x976B48,0x976C49,0x583C27,0x79563A,0x79563A,0x573D2C,0x5A3E29,0x7B5437,0x78563A,0x79563A,0x79563A,0x79563A,0xBF8758,0xBA875A,0x77553C,0x976B48,
0x976B48,0x946B4B,0x795839,0xBA8458,0xBA8458,0x745237,0xBE855A,0x986D4A,0x5A3E29,0xBB8559,0xBC8155,0x78563A,0x966B49,0x996B49,0x838A90,0x765230,
0x986A48,0x78563B,0x7A553A,0x976C4A,0x976C4A,0xB9845A,0x7A563C,0x956A47,0x666D73,0x986B4A,0x976C4A,0x79563A,0x583D28,0x956D49,0x7B573D,0x593E2B,
0x765134,0x57402E,0x966B49,0x7B573D,0x976C49,0x9A6F4C,0xBC855C,0x7A5C42,0x7D5436,0x78563A,0x79573C,0x79563A,0x765337,0x77583B,0xB67F56,0xBC8358,
0x775235,0x976A49,0x79563A,0x785539,0x735847,0x79573B,0x976C4A,0x996D4A,0x785539,0x583D2C,0xBE8456,0x593C2A,0x795638,0xBB845B,0x966E4B,0x946B4B,
0x976B48,0x77553A,0x553E2C,0xB67F56,0x78563D,0x593A25,0x7A5538,0x563F2D,0x79563A,0x775539,0x7F5B41,0x573D2C,0x78563A,0x78563B,0x986A46,0x976A49,
0x976B48,0x78543A,0xBC875F,0x976C4A,0x976C4A,0x7B5639,0x88888A,0x9A6E4B,0x976C4A,0x986C49,0x79563A,0x79563A,0x976B48,0x976C4A,0x7A583D,0x593E29},
};

// 64x256 atlas of 16x16 tiles: 0 grass top, 1 grass side, 2 dirt, 3 stone, 4 bark, 5 leaves, 6 log end, 16 birch, 17 oak, 18 redwood
static void makeTexture(C3D_Tex *tex, const int rgb[][3]) {
    u32 *out = (u32 *)tex->data;
    static u8 mod[16][768]; // textures painted in the Mod Maker
    bool has[128] = {};
    // built-in path textures on stone and planks; files on the SD card still win
    memcpy(mod[3], pathBlock3, 768); has[3] = true;
    memcpy(mod[7], pathBlock7, 768); has[7] = true;
    for (const std::string &dir : worldDirs) // later folders replace earlier ones
        for (int i = 0; i < 9; i++) {
            char path[128];
            u8 pix[768];
            snprintf(path, sizeof(path), "%s/block%d.bin", dir.c_str(), i);
            if (FILE *f = fopen(path, "rb")) {
                if (fread(pix, 768, 1, f) == 1) { memcpy(mod[i], pix, 768); has[i] = true; }
                fclose(f);
            }
        }
    for (int y = 0; y < 512; y++)
    for (int x = 0; x < 64; x++) {
        int tile = y / 16 * 4 + x / 16, px = x % 16, py = y % 16;
        int type = tile == 0 ? GRASS : tile == 1 || tile == 2 ? DIRT : tile < GAP ? tile : STONE; // GAP is where the block list used to end, so the atlas stays the same
        if (tile == 1 && py < 3 + (int)(rnd(px, 0, 5) * 3)) type = GRASS; // jagged edge
        int noise = 80 + (int)(rnd(x, y, 1234) * 40);
        if (tile == 4) noise = 75 + (int)(rnd(px, 3, 8) * 35) + (int)(rnd(x, y, 2) * 10); // bark stripes
        int c[3];
        for (int k = 0; k < 3; k++) c[k] = rgb[type][k] * noise / 100;
        if (type == DIRT && rnd(x, y, 77) < 0.04f) c[0] = c[1] = c[2] = 100; // pebbles
        for (int k = 0; k < 3; k++) if (c[k] > 255) c[k] = 255;
        if (tile < 3) // exact pixels
            for (int k = 0; k < 3; k++) c[k] = (art[tile][py * 16 + px] >> (16 - 8 * k)) & 255;
        if (tile == 4) { // bark: long, clean vertical lines
            const int tone[16] = {1,2,0,1,2,1,0,2,1,1,0,2,1,0,2,1};
            const int pal[3][3] = {{92, 66, 38}, {128, 96, 56}, {150, 115, 68}};
            int t = tone[px];
            if ((py + px * 5) % 11 == 0) t = 1; // break up the lines
            for (int k = 0; k < 3; k++) c[k] = pal[t][k] + (int)(rnd(x, y, 8) * 6);
        }
        if (tile == 6) { // cut end: bark border and rings
            int dx = abs(2 * px - 15), dy = abs(2 * py - 15), ring = (dx > dy ? dx : dy) / 2;
            int n = (int)(rnd(x, y, 9) * 10);
            bool dark = ring == 7 || ring == 5 || ring == 2;
            c[0] = (ring == 7 ? 90 : dark ? 158 : 190) + n;
            c[1] = (ring == 7 ? 64 : dark ? 122 : 154) + n;
            c[2] = (ring == 7 ? 38 : dark ? 74 : 98) + n / 2;
        }
        if (tile == 5) { // leaves: soft 2x2 clusters in close shades of green
            const int pal[4][3] = {{190, 92, 135}, {225, 128, 170}, {244, 162, 196}, {255, 200, 220}};
            int t = (int)(rnd((px + py / 2 % 2) / 2, py / 2, 41) * 3.99f);
            for (int k = 0; k < 3; k++) c[k] = pal[t][k];
        }
        if (tile == 7) { // planks: wide boards, soft seams, long grain
            int board = py / 4;
            const int tone[4] = {4, -5, 1, -2};
            bool seam = py % 4 == 3 || (px == (board == 0 ? 3 : 11) && board % 2 == 0);
            int grain = (int)(rnd((px + board * 3) / 5, py, 15) * 9) - 4;
            int n = tone[board] + grain - (seam ? 24 : 0);
            c[0] = 146 + n; c[1] = 102 + n; c[2] = 64 + n * 2 / 3;
        }
        if (tile == 16) { // birch: pale boards
            int n = (int)(rnd(px / 6, py, 31) * 8) + (py / 4 % 2) * 5 - (py % 4 == 3 ? 24 : 0);
            c[0] = 208 + n; c[1] = 188 + n; c[2] = 152 + n;
        }
        if (tile == 17) { // honey oak: upright grain
            int n = (int)(rnd(px, 1, 33) * 20) + (int)(rnd(px, py / 5, 34) * 8) - (px == 0 ? 16 : 0);
            c[0] = 176 + n; c[1] = 116 + n; c[2] = 62 + n / 2;
        }
        if (tile == 18) { // redwood: thin reddish boards
            int n = (int)(rnd(px / 7, py, 35) * 9) - (py % 4 == 3 ? 26 : 0);
            c[0] = 154 + n; c[1] = 90 + n; c[2] = 68 + n;
        }
        if (tile == 19) { // lantern glass: bright middle, amber edges, window bars
            int dx = abs(2 * px - 15), dy = abs(2 * py - 15), ring = (dx > dy ? dx : dy) / 2;
            bool bar = ring == 7 || px == 7 || py == 7;
            c[0] = bar ? 190 : 255; c[1] = bar ? 112 : 244 - ring * 12; c[2] = bar ? 40 : 170 - ring * 18;
        }
        if (tile == 20) { // dark iron-bound wood
            int n = (int)(rnd(x, y, 41) * 12) + (py % 8 == 0 ? 14 : 0);
            c[0] = 58 + n; c[1] = 40 + n; c[2] = 32 + n;
        }
        if (tile >= 21 && tile <= 26) { // lilac grey, blue, white, terracotta, honey wood, mahogany
            const int paint[6][3] = {{198, 188, 218}, {48, 140, 190}, {240, 242, 244}, {222, 122, 84}, {232, 188, 102}, {128, 66, 48}};
            int n = (int)(rnd(x, y, 51) * 8) - 4;
            if (tile >= 25 && py % 5 == 4) n -= 18; // wood grain
            if (py == 0 || px == 0) n += 16;          // light top edge, dark bottom edge
            if (py >= 14 || px == 15) n -= 26;
            if (tile <= 22 || tile == 24) { // woven fabric with a stitched border
                n += (px / 2 + py / 2) % 2 ? 6 : -6;
                if ((px == 2 || px == 13) && py % 3 && py > 1 && py < 14) n -= 24;
                if ((py == 2 || py == 12) && px % 3 && px > 1 && px < 14) n -= 24;
            }
            for (int k = 0; k < 3; k++) { c[k] = paint[tile - 21][k] + n; if (c[k] > 255) c[k] = 255; if (c[k] < 0) c[k] = 0; }
        }
        if (tile >= 56) { // the building blocks
            int n = (int)(rnd(x, y, 91) * 20) - 10;
            auto put = [&](int r, int g, int b) { c[0] = r + n; c[1] = g + n; c[2] = b + n; };
            int dx = abs(2 * px - 15), dy = abs(2 * py - 15), ring = (dx > dy ? dx : dy) / 2;
            int stone = (int)(rnd((px + py / 4 * 3) / 4, py / 4, 92) * 60);
            if (tile == 56) put(240, 240, 240);
            if (tile == 57) { int v = (py % 4 == 3 || (px + py / 4 * 3) % 5 == 0) ? 80 : 120 + stone; put(v, v, v); }
            if (tile == 58) { if (py % 4 == 3 || (px + py / 4 % 2 * 4) % 8 == 0) put(190, 180, 170); else put(166, 84, 66); }
            if (tile == 59) {
                if (py < 2 || py > 13 || py == 7 || py == 8) put(170, 128, 78); // shelves
                else {
                    const int book[4][3] = {{170, 50, 45}, {60, 100, 160}, {80, 135, 70}, {150, 100, 55}};
                    const int *k = book[(int)(rnd(px / 2, py / 8, 93) * 3.99f)];
                    put(k[0], k[1], k[2]);
                    if (px % 2 == 1) n -= 20, put(k[0], k[1], k[2]);
                }
            }
            if (tile == 60) { int v = ring == 7 ? 185 : ring == 6 ? 255 : 228 + (px + py) % 8 * 3; put(v, v, v); }
            if (tile == 61) { // carved pumpkin with a glowing face
                put(px % 5 == 0 ? 186 : 222, px % 5 == 0 ? 100 : 132, 30);
                bool eye = py >= 4 && py <= 6 && ((px >= 3 && px <= 5) || (px >= 10 && px <= 12));
                bool mouth = py >= 10 && py <= 12 && px >= 3 && px <= 12 && !(py == 10 && px % 4 == 1);
                if (eye || mouth) put(255, 232, 110);
            }
            if (tile == 62) { int v = (int)(rnd(px / 3, py / 3, 94) * 3.99f); put(150 + v * 35, 100 + v * 46, 55 + v * 30); }
            if (tile == 63) { int v = 150 + (int)(rnd(px / 2, py / 2, 95) * 105); put(v, v, v); }
            for (int k = 0; k < 3; k++) c[k] = c[k] > 255 ? 255 : c[k] < 0 ? 0 : c[k];
        }
        int alpha = 255;
        mcPixel(tile, px, py, c);
        if (tile == 31) { // tilled soil with furrows
            int n = (int)(rnd(x, y, 61) * 12) - (px % 4 == 0 ? 28 : 0);
            c[0] = 108 + n; c[1] = 74 + n; c[2] = 48 + n;
        }
        if (tile >= 27 && tile <= 30) { // wheat, four stages
            const int tall[4] = {4, 7, 11, 14};
            int top = 16 - tall[tile - 27];
            bool stalk = px % 3 == 2 && py >= top;
            bool leaf = px % 3 == 0 && py % 4 == 1 && py > top;
            bool head = tile == 30 && px % 3 != 0 && py >= top && py < top + 5;
            alpha = stalk || leaf || head ? 255 : 0;
            int n = (int)(rnd(x, y, 62) * 24);
            if (tile == 30) { c[0] = 204 + n; c[1] = 164 + n; c[2] = 52 + n; }
            else { c[0] = 56 + n + (tile - 27) * 16; c[1] = 140 + n; c[2] = 40 + n / 2; }
        }
        if (tile >= 32 && tile <= 47) { // carrot, potato, tomato, cabbage: four stages each
            int kind = (tile - 32) / 4, stage = (tile - 32) % 4, n = (int)(rnd(x, y, 63) * 24);
            int dx = abs(px - 4) < abs(px - 11) ? abs(px - 4) : abs(px - 11); // two plants per picture
            alpha = 0;
            auto dot = [&](bool on, int r, int g, int b) {
                if (on) { c[0] = r + n; c[1] = g + n; c[2] = b + n / 2; alpha = 255; }
            };
            if (kind == 0) { // carrot: feathery leaves, orange roots when ripe
                const int tall[4] = {4, 7, 10, 12};
                dot(py >= 16 - tall[stage] && (dx == 0 || (dx <= 2 && (py + dx) % 3 == 0)), 60, 150, 40);
                dot(stage == 3 && py >= 11 && dx <= (py < 14 ? 1 : 0), 220, 110, 20);
            } else if (kind == 1) { // potato: leafy bush, flowers and potatoes when ripe
                const int tall[4] = {3, 6, 9, 11};
                int top = 16 - tall[stage];
                dot(py >= top && px > 0 && px < 15 && (dx == 0 || rnd(px / 2, py / 2, 64) < 0.6f), 45, 112, 42);
                dot(stage == 3 && dx == 0 && py >= top && py < top + 2, 220, 215, 228);
                dot(stage == 3 && py >= 13 && dx <= 2, 180, 140, 80);
            } else if (kind == 2) { // tomato: vine on a stake
                const int tall[4] = {4, 8, 12, 14};
                int top = 16 - tall[stage];
                dot(py >= top && px > 2 && px < 13 && (px + py * 2) % 5 < 2, 55, 135, 45);
                dot((px == 7 || px == 8) && py >= top, 125, 88, 52);
                const int fx[4] = {2, 10, 9, 3}, fy[4] = {7, 5, 11, 12};
                for (int i = 0; i < 4 && stage >= 2; i++)
                    dot(px >= fx[i] && px < fx[i] + 3 && py >= fy[i] && py < fy[i] + 3,
                        stage == 3 ? 208 : 130, stage == 3 ? 38 : 180, stage == 3 ? 28 : 60);
            } else { // cabbage: a round head that swells
                const int size[4] = {3, 5, 6, 7};
                float r = size[stage], ex = (px - 7.5f) / r, ey = (py - (16 - r * 0.8f)) / (r * 0.8f);
                float d = ex * ex + ey * ey;
                dot(d <= 1.1f, 70, 138, 58);
                dot(d <= 0.6f, 130, 188, 88);
                dot(d <= 0.6f && (px == 7 || px - py == -3 || px + py == 18), 176, 214, 132);
            }
        }
        if (tile == 48) { // seagrass blades
            bool blade = (px % 4 == 1 && py > 2 + px / 2) || (px % 4 == 2 && py > 7 && py % 3 == 0);
            alpha = blade ? 255 : 0;
            int n = (int)(rnd(x, y, 67) * 30);
            c[0] = 40 + n; c[1] = 135 + n; c[2] = 60 + n / 2;
        }
        if (tile == 55) { // tall grass blades
            const int tall[16] = {0, 9, 12, 7, 0, 14, 10, 15, 8, 0, 13, 11, 16, 6, 10, 0};
            alpha = py >= 16 - tall[px] ? 255 : 0;
            int n = (int)(rnd(x, y, 71) * 20) + (15 - py) * 4; // lighter tips
            c[0] = 55 + n; c[1] = 135 + n; c[2] = 40 + n / 2;
        }
        if (tile == 5 && tropical) { // jungle leaves
            const int pal[4][3] = {{45, 105, 30}, {70, 140, 38}, {100, 170, 46}, {140, 196, 60}};
            int t = (int)(rnd((px + py / 2 % 2) / 2, py / 2, 41) * 3.99f);
            for (int k = 0; k < 3; k++) c[k] = pal[t][k];
        }
        if (tile == 8) { // sand
            // soft tan speckles, mostly the middle shades with a few light and dark grains
            const int pal[6][3] = {{191, 171, 124}, {205, 186, 139}, {214, 198, 152}, {219, 207, 163}, {227, 217, 173}, {236, 230, 195}};
            float pick = rnd(x, y, 17);
            int t = pick < 0.07f ? 0 : pick < 0.22f ? 1 : pick < 0.45f ? 2 : pick < 0.76f ? 3 : pick < 0.93f ? 4 : 5;
            for (int k = 0; k < 3; k++) c[k] = pal[t][k];
        }
        if (tile == 9) { // glass: frame and glint, the rest see-through
            bool frame = px == 0 || py == 0 || px == 15 || py == 15;
            bool glint = px + py == 7 || px + py == 9;
            alpha = frame || glint ? 255 : 0;
            c[0] = 205; c[1] = 232; c[2] = 242;
        }
        if (tile == 10 || tile == 11) { // flowers on a see-through background
            int dx = px - 8, dy = py - 5, d = dx * dx + dy * dy;
            bool petal = d <= 10, middle = d <= 2;
            bool stem = (px == 8 && py > 7) || (py == 11 && px > 8 && px < 12) || (py == 13 && px > 4 && px < 8);
            alpha = petal || stem ? 255 : 0;
            if (stem && !petal) { c[0] = 50; c[1] = 130; c[2] = 40; }
            else if (tile == 10) { c[0] = middle ? 90 : 220; c[1] = middle ? 20 : 40; c[2] = middle ? 25 : 50; }
            else { c[0] = middle ? 215 : 250; c[1] = middle ? 130 : 220; c[2] = middle ? 20 : 50; }
        }
        if (tile == 12) { // torch: stick with a flame
            bool stick = px >= 7 && px <= 8 && py >= 7, flame = px >= 6 && px <= 9 && py >= 3 && py < 7;
            alpha = stick || flame ? 255 : 0;
            c[0] = flame ? 255 : 120; c[1] = flame ? (py < 5 ? 220 : 150) : 85; c[2] = flame ? 60 : 45;
        }
        if (tile == 13) { // water
            int n = (int)(rnd(x / 3, y, 19) * 30);
            c[0] = 40 + n / 2; c[1] = 100 + n; c[2] = 215 + n; alpha = 165;
        }
        if (tile == 13 && fancyWater) {
            u32 w = lagoonPixel(px, py, 0);
            c[0] = w >> 24; c[1] = (w >> 16) & 255; c[2] = (w >> 8) & 255; alpha = w & 255;
        }
        if (tile >= CUTE_TILE && tile < CUTE_TILE + 16) {
            for (int k = 0; k < 3; k++) c[k] = cuteTiles[((tile - CUTE_TILE) * 256 + py * 16 + px) * 3 + k];
            alpha = 255;
        }
        if (has[tile]) {
            for (int k = 0; k < 3; k++) c[k] = mod[tile][(py * 16 + px) * 3 + k];
            alpha = 255;
        }
        if (tile == 14 || tile == 15) { // pink and white cloth
            int n = (int)(rnd(x, y, 23) * 14) + ((px + py) % 2) * 6;
            if (tile == 14) { c[0] = 222 + n; c[1] = 132 + n; c[2] = 148 + n; }
            else c[0] = c[1] = c[2] = 225 + n;
            alpha = 255;
        }
        if (tile >= 49 && tile <= 54) { // the pink set
            auto paint = [&](int r, int g, int b) { c[0] = r; c[1] = g; c[2] = b; };
            int n = (int)(rnd(x, y, 91) * 14) - 7;
            bool seam = py % 5 == 4 || (px == (py / 5 * 7 + 3) % 16);
            alpha = 255;
            if (tile == 49 || tile == 54) { // pink boards
                if (seam) paint(196, 112, 142); else paint(236 + n, 164 + n, 186 + n);
                if (tile == 54) { // door top: round window with a cross bar
                    int d = (2 * px - 15) * (2 * px - 15) + (2 * py - 15) * (2 * py - 15);
                    if (d < 100) paint(190, 226, 245);
                    if (d >= 100 && d < 170) paint(255, 240, 244);
                    if (d < 100 && (px == 8 || py == 8)) paint(255, 240, 244);
                }
            } else if (tile == 50) { // bark
                int k = (px % 4 == 0 ? -22 : 0) + n;
                paint(98 + k, 56 + k, 72 + k);
            } else if (tile == 51) { // cut end with rings
                int ring = abs(2 * px - 15) > abs(2 * py - 15) ? abs(2 * px - 15) : abs(2 * py - 15);
                if (ring > 12) paint(98 + n, 56 + n, 72 + n);
                else if (ring % 4 == 1) paint(206, 122, 148);
                else paint(244 + n, 180 + n, 198 + n);
            } else if (tile == 52) { // blossom leaves
                float shade = rnd(px / 2, py / 2, 57);
                if (shade < 0.3f) paint(206, 100, 146); else if (shade < 0.8f) paint(238 + n, 146 + n, 186 + n); else paint(252, 190, 214);
                int fx = px % 8 - 3, fy = (py + px / 8 * 4) % 8 - 3;
                if (abs(fx) + abs(fy) == 1) paint(255, 232, 240);
                if (!fx && !fy) paint(255, 214, 90);
            } else { // bloom: three little flowers on stems
                alpha = 0;
                const int at[3][2] = {{4, 6}, {11, 3}, {9, 10}};
                for (auto &f : at) {
                    int dx = px - f[0], dy = py - f[1];
                    if (!dx && dy > 0) { paint(80, 150, 70); alpha = 255; }
                    if (dx * dx + dy * dy <= 4) { paint(248, 160, 196); alpha = 255; }
                    if (!dx && !dy) paint(255, 224, 100);
                }
            }
        }
        if ((tile == 5 && !tropical) || tile == 52) { // cherry blossoms: many small five petal flowers
            // x, y, shade of each flower; they wrap round the tile edges
            const int fl[11][3] = {{2,2,2}, {7,1,0}, {12,3,1}, {4,6,1}, {9,6,2}, {14,8,0}, {1,10,0}, {6,11,2}, {11,11,1}, {3,14,1}, {13,14,2}};
            const int petal[3][3] = {{214, 92, 145}, {242, 143, 188}, {255, 194, 220}};
            float back = rnd(px, py, 61);
            c[0] = back < 0.5f ? 112 : 150; c[1] = back < 0.5f ? 40 : 58; c[2] = back < 0.5f ? 78 : 104;
            alpha = back > 0.72f ? 0 : 255; // little gaps between the flowers
            for (const auto &f : fl) {
                int dx = ((px - f[0] + 24) & 15) - 8, dy = ((py - f[1] + 24) & 15) - 8;
                if (dx * dx + dy * dy > 5 || (abs(dx) == 2 && abs(dy) == 1 && dx * dy > 0)) continue;
                for (int k = 0; k < 3; k++) c[k] = petal[f[2]][k];
                if (abs(dx) + abs(dy) == 1) for (int k = 0; k < 3; k++) c[k] = c[k] * 9 / 10;
                if (!dx && !dy) { c[0] = 150; c[1] = 30; c[2] = 80; }
                alpha = 255;
            }
        }
        if (tile == 80 || tile == 81) { // TNT: red sticks with a white label, fuses on top
            const char *word[5] = {"111.1..1.111", ".1..11.1..1.", ".1..1.11..1.", ".1..1..1..1.", ".1..1..1..1."};
            int red = px % 4 == 3 ? 130 : 205;
            c[0] = red, c[1] = 45, c[2] = 40, alpha = 255;
            if (tile == 80 && py >= 4 && py < 11) {
                const bool ink = py >= 5 && py < 10 && px >= 2 && px < 14 && word[py - 5][px - 2] == '1';
                c[0] = c[1] = c[2] = ink ? 30 : 235;
            }
            if (tile == 81 && px % 4 == 1 && py % 4 == 1) c[0] = c[1] = c[2] = 40;
        }

        int m = 0; // the GPU stores pixels in 8x8 Z-order blocks
        for (int b = 0; b < 3; b++) m |= ((x >> b) & 1) << (2 * b) | ((y >> b) & 1) << (2 * b + 1);
        out[((y / 8) * 8 + x / 8) * 64 + m] = (u32)c[0] << 24 | c[1] << 16 | c[2] << 8 | alpha;
    }
    C3D_TexFlush(tex);
}
const int MAXV = 50000 * 6;

static float waterSky[3] = {80, 135, 210}; // the sky color the water reflects
// detailed clouds: one big picture made at the start, wrapped around a dome over your head
const int CLOUD = 256, DOME_A = 32, DOME_E = 14;
// how much cloud (0 to 255) and how sunlit it is, for every pixel. The picture repeats
static void cloudPixels(u8 *cover, u8 *light) {
    float *n = (float *)calloc(CLOUD * CLOUD, sizeof(float)); // 256 KB, given back below
    if (!n) { memset(cover, 0, CLOUD * CLOUD); memset(light, 0, CLOUD * CLOUD); return; }
    float *sum = n;
    auto spot = [](int x, int y, int s) {
        unsigned h = (unsigned)x * 374761393u + (unsigned)y * 668265263u + (unsigned)s * 2246822519u;
        h = (h ^ (h >> 13)) * 1274126177u;
        return ((h ^ (h >> 16)) & 255) / 255.0f;
    };
    float amp = 0.5f;
    for (int size = 64; size >= 2; size /= 2, amp *= 0.54f) { // big shapes first, then finer fluff
        int cells = CLOUD / size;
        for (int y = 0; y < CLOUD; y++)
            for (int x = 0; x < CLOUD; x++) {
                int gx = x / size, gy = y / size;
                float fx = (x % size) / (float)size, fy = (y % size) / (float)size;
                fx = fx * fx * (3 - 2 * fx); fy = fy * fy * (3 - 2 * fy);
                float a = spot(gx, gy, size), b = spot((gx + 1) % cells, gy, size);
                float c = spot(gx, (gy + 1) % cells, size), d = spot((gx + 1) % cells, (gy + 1) % cells, size);
                float v = (a + (b - a) * fx) * (1 - fy) + (c + (d - c) * fx) * fy;
                if (size <= 16 && size >= 4) v = fabsf(v * 2 - 1); // rounded billows
                n[y * CLOUD + x] += amp * v;
            }
    }
    float low = 99, high = -99;
    for (int i = 0; i < CLOUD * CLOUD; i++) { if (n[i] < low) low = n[i]; if (n[i] > high) high = n[i]; }
    for (int i = 0; i < CLOUD * CLOUD; i++) sum[i] = (n[i] - low) / (high - low);
    for (int y = 0; y < CLOUD; y++)
        for (int x = 0; x < CLOUD; x++) {
            int i = y * CLOUD + x;
            float v = sum[i], d = (v - 0.43f) / 0.22f;
            d = d < 0 ? 0 : d > 1 ? 1 : d;
            d = d * d * (3 - 2 * d);
            // compare with the pixels toward the sun: thinner that way means a lit edge
            float near = sum[y * CLOUD + (x + 2) % CLOUD], wide = sum[((y + 3) % CLOUD) * CLOUD + (x + 7) % CLOUD];
            float l = 0.72f + (v - near) * 3.0f + (v - wide) * 1.6f - (v - 0.55f) * 0.9f;
            l = l < 0 ? 0 : l > 1 ? 1 : l;
            cover[i] = (u8)(d * 245);
            light[i] = (u8)(l * 255);
        }
    free(n);
}
// the dome, seen from the middle. u v look up into a flat layer of clouds, so far ones get small
static int cloudMesh(Vtx *v, const float *eye, float sec, const u8 *shade) {
    int count = 0;
    for (int e = 0; e < DOME_E; e++)
        for (int a = 0; a < DOME_A; a++) {
            const int corner[6][2] = {{0, 0}, {1, 0}, {1, 1}, {0, 0}, {1, 1}, {0, 1}};
            for (int q = 0; q < 6; q++) {
                float up = powf((e + corner[q][1]) / (float)DOME_E, 1.5f) * 1.5708f;
                float round = (a + corner[q][0]) * 6.2831853f / DOME_A;
                float dx = cosf(up) * cosf(round), dy = sinf(up), dz = cosf(up) * sinf(round);
                v[count++] = {eye[0] + dx * 50, eye[1] + dy * 50, eye[2] + dz * 50,
                              dx / (dy + 0.14f) * 0.2f - sec, dz / (dy + 0.14f) * 0.2f, shade[0], shade[1], shade[2], 0};
            }
        }
    return count;
}
// colors of the sunlit and shaded sides for this time of day
static void cloudColors(float day, float dusk, float gloom, u8 *lit, u8 *shade) {
    const float l[3][3] = {{78, 84, 112}, {255, 246, 224}, {255, 168, 82}}; // night, day, sunset
    const float d[3][3] = {{26, 28, 46}, {128, 144, 170}, {54, 48, 70}};
    for (int i = 0; i < 3; i++) {
        float a = l[0][i] + (l[1][i] - l[0][i]) * day, b = d[0][i] + (d[1][i] - d[0][i]) * day;
        a += (l[2][i] - a) * dusk; b += (d[2][i] - b) * dusk;
        a += (b - a) * gloom * 0.8f;
        a += (cloudTint[i] - a) * cloudTint[3];
        b += (cloudTint[i] * 0.6f - b) * cloudTint[3];
        lit[i] = (u8)a; shade[i] = (u8)b;
    }
}
// draws the clouds behind everything. Call with the world's shader and camera already set
static void drawClouds(const float *eye, float sec, float day, float dusk, float gloom) {
    static C3D_Tex tex;
    static Vtx *v = nullptr;
    static bool ready = false;
    if (!v) {
        v = (Vtx *)linearAlloc(DOME_A * DOME_E * 6 * sizeof(Vtx));
        u8 *both = (u8 *)malloc(CLOUD * CLOUD * 2);
        ready = v && both && C3D_TexInit(&tex, CLOUD, CLOUD, GPU_LA8);
        if (ready) {
            cloudPixels(both, both + CLOUD * CLOUD);
            u16 *out = (u16 *)tex.data;
            for (int y = 0; y < CLOUD; y++)
                for (int x = 0; x < CLOUD; x++) {
                    int m = 0; // the GPU stores pixels in 8x8 Z-order blocks
                    for (int b = 0; b < 3; b++) m |= ((x >> b) & 1) << (2 * b) | ((y >> b) & 1) << (2 * b + 1);
                    out[((y / 8) * (CLOUD / 8) + x / 8) * 64 + m] = both[CLOUD * CLOUD + y * CLOUD + x] << 8 | both[y * CLOUD + x];
                }
            C3D_TexFlush(&tex);
            C3D_TexSetFilter(&tex, GPU_LINEAR, GPU_LINEAR);
            C3D_TexSetWrap(&tex, GPU_REPEAT, GPU_REPEAT);
        }
        free(both);
    }
    if (!ready) return;
    u8 lit[3], shade[3];
    cloudColors(day, dusk, gloom, lit, shade);
    int count = cloudMesh(v, eye, sec, shade);
    GSPGPU_FlushDataCache(v, count * sizeof(Vtx));
    C3D_BufInfo *buffers = C3D_GetBufInfo();
    BufInfo_Init(buffers);
    BufInfo_Add(buffers, v, sizeof(Vtx), 3, 0x210);
    C3D_TexBind(0, &tex);
    C3D_TexEnv *env = C3D_GetTexEnv(0);
    C3D_TexEnvInit(env); // the picture mixes the shaded color into the sunlit one
    C3D_TexEnvSrc(env, C3D_RGB, GPU_CONSTANT, GPU_PRIMARY_COLOR, GPU_TEXTURE0);
    C3D_TexEnvFunc(env, C3D_RGB, GPU_INTERPOLATE);
    C3D_TexEnvSrc(env, C3D_Alpha, GPU_TEXTURE0, GPU_CONSTANT, GPU_CONSTANT);
    C3D_TexEnvFunc(env, C3D_Alpha, GPU_MODULATE);
    C3D_DepthTest(false, GPU_ALWAYS, GPU_WRITE_COLOR);
    C3D_AlphaTest(false, GPU_ALWAYS, 0);
    const int ring = DOME_A * 6;
    for (int e = 0; e < DOME_E; e++) { // fade into the haze near the horizon
        float fade = (e - 0.5f) / 5;
        fade = fade < 0 ? 0 : fade > 1 ? 1 : fade;
        if (!fade) continue;
        C3D_TexEnvColor(env, C2D_Color32(lit[0], lit[1], lit[2], (int)(255 * fade)));
        C3D_DrawArrays(GPU_TRIANGLES, e * ring, ring);
    }
}
// soft clouds: three small pictures made once, then drawn flat like any other 2D picture
static void softClouds(float sy, float cy, float sps, float cps, float drift, float day, float dusk, float gloom) {
    static C3D_Tex tex[3];
    static const Tex3DS_SubTexture whole = {128, 64, 0.0f, 1.0f, 1.0f, 0.0f};
    static int made = -1;
    if (made < 0) {
        const int lump[3][5][3] = {{{34, 42, 18}, {56, 31, 25}, {80, 35, 22}, {100, 43, 15}, {66, 44, 18}},
                                   {{28, 44, 14}, {48, 38, 19}, {70, 29, 23}, {90, 41, 18}, {106, 45, 12}},
                                   {{36, 40, 16}, {54, 42, 17}, {74, 37, 21}, {94, 35, 17}, {108, 44, 11}}};
        for (made = 0; made < 3 && C3D_TexInit(&tex[made], 128, 64, GPU_RGBA8); made++) {
            u32 *out = (u32 *)tex[made].data;
            for (int y = 0; y < 64; y++)
                for (int x = 0; x < 128; x++) {
                    float body = 0;
                    for (auto &l : lump[made]) {
                        float dx = x - l[0], dy = y - l[1];
                        float d = 1 - sqrtf(dx * dx + dy * dy) / l[2];
                        if (d > 0) body += d;
                    }
                    auto grain = [&](int size) { // smooth noise, for a little fluff
                        int gx = x / size, gy = y / size;
                        float fx = (x % size) / (float)size, fy = (y % size) / (float)size;
                        float top = rnd(gx, gy, size + made) * (1 - fx) + rnd(gx + 1, gy, size + made) * fx;
                        float low = rnd(gx, gy + 1, size + made) * (1 - fx) + rnd(gx + 1, gy + 1, size + made) * fx;
                        return top * (1 - fy) + low * fy - 0.5f;
                    };
                    float d = (body + (grain(16) * 0.5f + grain(8) * 0.25f) * (body > 0 ? 1 : 0)) * 1.5f;
                    d *= y > 46 ? (58 - y) / 12.0f : 1; // flatter underneath
                    d = d < 0 ? 0 : d > 1 ? 1 : d;
                    d = d * d * (3 - 2 * d); // soft edge
                    int m = 0;
                    for (int b = 0; b < 3; b++) m |= ((x >> b) & 1) << (2 * b) | ((y >> b) & 1) << (2 * b + 1);
                    out[((y / 8) * 16 + x / 8) * 64 + m] = 0xFFFFFF00u | (u8)(d * 235);
                }
            C3D_TexFlush(&tex[made]);
            C3D_TexSetFilter(&tex[made], GPU_LINEAR, GPU_LINEAR);
        }
    }
    u8 lit[3], shade[3], under[3];
    cloudColors(day, dusk, gloom, lit, shade);
    for (int i = 0; i < 3; i++) under[i] = (u8)((lit[i] + shade[i]) / 2); // a gentle shadow, not a dark one
    for (int i = 0; i < 11 && made == 3; i++) {
        float round = i * 2.39996f + drift, high = 0.2f + (i * 4 % 11) * 0.045f;
        float dx = cosf(high) * sinf(round), dy = sinf(high), dz = cosf(high) * cosf(round);
        float ahead = sy * cps * dx + sps * dy + cy * cps * dz;
        if (ahead < 0.45f) continue;
        float px = 200 + (cy * dx - sy * dz) / ahead * 230;
        float py = 120 - (-sps * sy * dx + cps * dy - sps * cy * dz) / ahead * 230;
        float size = (0.95f + (i % 3) * 0.3f) * cloudSize;
        u8 see = high < 0.3f ? 170 : 235; // hazier near the horizon
        u32 top = C2D_Color32(lit[0], lit[1], lit[2], see), bottom = C2D_Color32(under[0], under[1], under[2], see);
        C2D_ImageTint tint;
        C2D_SetImageTint(&tint, C2D_TopLeft, top, 1);
        C2D_SetImageTint(&tint, C2D_TopRight, top, 1);
        C2D_SetImageTint(&tint, C2D_BotLeft, bottom, 1);
        C2D_SetImageTint(&tint, C2D_BotRight, bottom, 1);
        C2D_Image picture = {&tex[i % 3], &whole};
        C2D_DrawImageAt(picture, px - 64 * size, py - 32 * size, 0, &tint, size, size);
    }
}
// Frutiger Aero sky, painted behind the blocks: two rainbows and puffy glossy clouds
static void aeroSky(float yaw, float horizon, float sec, float day, float dusk, float gloom) {
    auto across = [&](float az) { // where a compass direction lands on the screen
        float d = fmodf(az - yaw, 6.2831853f);
        if (d > 3.14159f) d -= 6.2831853f;
        if (d < -3.14159f) d += 6.2831853f;
        return d;
    };
    float d = across(0.9f);
    if (day > 0.6f && dusk < 0.3f && gloom < 0.2f && fabsf(d) < 1.3f) {
        const u8 bow[6][3] = {{255,80,120}, {255,160,60}, {255,235,60}, {80,230,120}, {50,210,255}, {170,90,255}};
        float cx = 200 + tanf(d) * 230;
        for (int arc = 0; arc < 2; arc++)
            for (int band = 0; band < 6; band++) {
                float rx = 190 + arc * 55 - band * 4, ry = 120 + arc * 40 - band * 4;
                u32 col = C2D_Color32(bow[band][0], bow[band][1], bow[band][2], arc ? 100 : 160);
                for (int i = 0; i < 24; i++) {
                    float a = i * 3.14159f / 24, b = (i + 1) * 3.14159f / 24;
                    C2D_DrawLine(cx + cosf(a) * rx, horizon - sinf(a) * ry, col, cx + cosf(b) * rx, horizon - sinf(b) * ry, col, 4, 0);
                }
            }
    }
    float light = 0.25f + 0.75f * day;
    u8 r = (u8)(250 * light), g = (u8)((250 - 35 * dusk - 20 * gloom) * light), b = (u8)((255 - 20 * dusk) * light);
    u32 shade = C2D_Color32(r * 9 / 10, g * 92 / 100, b, 255), top = C2D_Color32(r, g, b, 255);
    const float puff[5][3] = {{-22, 4, 13}, {-6, -5, 19}, {14, -1, 16}, {28, 6, 10}, {4, 7, 15}};
    for (int i = 0; i < 14; i++) {
        float off = across(i * 0.449f + sec * 0.008f);
        if (fabsf(off) > 1.2f) continue;
        float size = 0.45f + (i % 4) * 0.25f;
        float x = 200 + tanf(off) * 230, y = horizon - 30 - (i * 47 % 110);
        for (auto &p : puff) C2D_DrawCircleSolid(x + p[0] * size, y + p[1] * size + 3, 0, p[2] * size, shade);
        for (auto &p : puff) C2D_DrawCircleSolid(x + p[0] * size, y + p[1] * size, 0, p[2] * size, top);
    }
}
// soap bubbles floating up in front of everything, each with a little shine
static void aeroBubbles(float sec) {
    for (int i = 0; i < 9; i++) {
        float x = fmodf(i * 97.0f, 390) + sinf(sec * 0.7f + i) * 14, y = 260 - fmodf(i * 61 + sec * (9 + i % 3 * 5), 280);
        float r = 4 + i % 4 * 3;
        C2D_DrawCircleSolid(x, y, 0, r, C2D_Color32(255, 190, 240, 55));
        C2D_DrawCircleSolid(x, y, 0, r - 1.2f, C2D_Color32(190, 240, 255, 40));
        C2D_DrawCircleSolid(x - r * 0.35f, y - r * 0.35f, 0, r * 0.22f + 0.5f, C2D_Color32(255, 255, 255, 220));
    }
}
// what one point of the water looks like from your eye: reflected trees, land and sky
static void waterColor(int cx, int cz, const float *eye, float time, u8 *out) {
    float wave = sinf(cx * 1.1f + cz * 0.5f + time * 1.4f) + sinf(cz * 1.7f - cx * 0.4f - time * 1.8f);
    float dx = cx - eye[0], dy = 7 - eye[1], dz = cz - eye[2];
    float len = sqrtf(dx * dx + dy * dy + dz * dz) + 0.001f;
    dx /= len; dy /= len; dz /= len;
    float up = fabsf(dy) + 0.01f * wave; // the bounced ray, wobbled by the waves
    float rx = dx + 0.07f * wave, rz = dz - 0.055f * wave; // wavy reflections
    float r = waterSky[0], g = waterSky[1], b = waterSky[2]; // sky
    bool hit = false;
    float x = cx, y = 7.05f, z = cz;
    for (int i = 0; i < 14 && !hit && y < H; i++) {
        x += rx * 1.5f; y += up * 1.5f; z += rz * 1.5f;
        if (x < 0 || z < 0 || x >= W || z >= D) break; // past the world's edge is sky
        int t = get((int)floorf(x), (int)floorf(y), (int)floorf(z));
        if (t && isCube(t)) {
            hit = true;
            if (t == LEAF || t == LEAFP || t == GRASS) { r = 45; g = 100; b = 95; }
            else if (t == SAND) { r = 120; g = 165; b = 160; }
            else { r = 65; g = 100; b = 120; }
        }
    }
    int deep = 0; // water blocks under the 4 cells that meet here (0 to 16)
    for (int ox = -1; ox <= 0; ox++)
        for (int oz = -1; oz <= 0; oz++)
            for (int k = 6; k > 2 && isWet(get(cx + ox, k, cz + oz)); k--) deep++;
    float d = (deep - 4) / 12.0f;
    d = d < 0 ? 0 : d > 1 ? 1 : d;
    // looking down you see into the water, looking far you see the reflection
    float flat = 1 - (up > 1 ? 1 : up);
    float mirror = 0.18f + 0.74f * flat * flat; // clear up close, mirror far away
    float body[3] = {70 - 50 * d, 185 - 120 * d, 205 - 70 * d}, sky[3] = {r, g, b}; // turquoise shallows, blue deeps
    // the sun sparkling on the waves
    float sun = hit ? 0 : (rx * 0.55f + up * 0.6f + rz * 0.58f - 0.9f) * 12;
    sun = sun < 0 ? 0 : sun > 1 ? 1 : sun;
    if (wave < 0.3f) sun *= 0.3f;
    for (int i = 0; i < 3; i++) {
        float c = (body[i] * (1 - mirror) + sky[i] * mirror) * 1.2f; // the texture darkens a little
        c += wave * 6; // gentle light and shade
        float twinkle = sinf(cx * 12.9f + cz * 7.3f + time * 3.0f);
        float shine = sun + (!hit && wave > 0.9f && twinkle > 0.55f ? (twinkle - 0.55f) * 2 : 0);
        c += (255 - c) * (shine > 1 ? 1 : shine);
        out[i] = (u8)(c < 0 ? 0 : c > 255 ? 255 : c);
    }
    if (shaderNow() == AERO) { // clear turquoise water
        const int aqua[3] = {50, 205, 222};
        for (int k = 0; k < 3; k++) out[k] = (out[k] + aqua[k] * 2) / 3;
    }
}
static void waveWater(Vtx *v, int from, int to, float time, const float *eye) {
    static u8 color[W + 1][D + 1][3];
    static unsigned done[W + 1][D + 1], pass = 0;
    pass++; // each corner is worked out once a frame, then shared
    for (int i = from; i < to; i++) {
        if (v[i].y < 6.5f || v[i].y > 7.01f) continue; // only the lake surface
        float x = v[i].x, z = v[i].z;
        int cx = (int)(x + 0.5f), cz = (int)(z + 0.5f);
        if (cx < 0 || cx > W || cz < 0 || cz > D) continue;
        if (get(cx, 7, cz) == WATER || get(cx - 1, 7, cz) == WATER || get(cx, 7, cz - 1) == WATER || get(cx - 1, 7, cz - 1) == WATER) continue; // a waterfall
        // new spots are colored at once, then they take turns, so a frame stays quick
        if (done[cx][cz] != pass && (!done[cx][cz] || ((pass + cx + cz * 2) & 3) == 0)) {
            done[cx][cz] = pass;
            waterColor(cx, cz, eye, time, color[cx][cz]);
        }
        v[i].y = 6.80f + 0.10f * (sinf(x * 1.1f + z * 0.5f + time * 1.4f) + sinf(z * 1.7f - x * 0.4f - time * 1.8f));
        v[i].r = color[cx][cz][0];
        v[i].g = color[cx][cz][1];
        v[i].b = color[cx][cz][2];
    }
}

// falling water: mesh() adds thin streaks on waterfall faces, flowWater() slides them down
const int MAXFALL = 900;
static struct Fall { int i; float top, phase; } fall[MAXFALL];
static int fallCount = 0;
static void flowWater(Vtx *v, float time) {
    for (int k = 0; k < fallCount; k++) {
        const Fall &f = fall[k];
        float t = time * 1.6f + f.phase;
        float y = f.top - (t - floorf(t)) * 0.65f; // the streak is 0.35 long, so it stays on its block
        Vtx *q = v + f.i;
        q[0].y = q[1].y = q[3].y = y;
        q[2].y = q[4].y = q[5].y = y - 0.35f;
    }
}

// waving plants: mesh() notes the corners that move, swayPlants() moves them every few frames
static bool windOn = true; // Chat: /wind on or off
static int safeLevel = 0;  // goes up each time a world freezes while starting, and skips more drawing
const int MAXSWAY = MAXV; // room for every corner in the mesh, so no tree or plant is left still
// positions and strength are kept as small whole numbers to save memory
static struct Sway { int i; short x, y, z, amp; } sway[MAXSWAY];
static int swayCount = 0;
static void addSway(int i, const Vtx &v, float amp) {
    if (swayCount < MAXSWAY) sway[swayCount++] = {i, (short)(v.x * 256), (short)(v.y * 256), (short)(v.z * 256), (short)(amp * 1000)};
}
static void swayPlants(Vtx *v, float time, float gust, const float *eye) {
    static float wave[256];
    static bool ready = false;
    if (!ready) {
        for (int i = 0; i < 256; i++) wave[i] = sinf(i * 6.2831853f / 256);
        ready = true;
    }
    auto turn = [&](float a) { return wave[(int)(a * 40.74f) & 255]; }; // quick sine
    for (int k = 0; k < swayCount; k++) {
        const Sway &s = sway[k];
        const float x = s.x / 256.0f, y = s.y / 256.0f, z = s.z / 256.0f;
        if (fabsf(x - eye[0]) > 30 || fabsf(z - eye[2]) > 30) continue; // too far to notice
        // the same spot always moves the same way, so leaf blocks stay joined
        float a = s.amp * 0.001f * gust;
        v[s.i].x = x + a * turn(time * 2.0f + x * 0.9f + z * 0.7f + y * 0.5f + 100);
        v[s.i].z = z + a * turn(time * 1.6f + z * 0.8f - x * 0.6f + 100);
    }
}

// Only faces that touch air. Sides are shaded darker than the top.
// from/to limit it to a few cells (used for the thing in your hand)
const int PORTALN = 16, BITS = 4, PORTALV = PORTALN * PORTALN * 6 + BITS * 6, MAXPORTAL = 24;
struct PortalCell { int start, x, y, z; bool alongX; };
static PortalCell portalCells[MAXPORTAL];
static int portalCount = 0;
static void portalQuad(Vtx *v, int &n, const PortalCell &c, float a0, float y0, float a1, float y1, float deep, const u8 *col) {
    const float u = (23 % 4 * 16 + 8) / 64.0f, tv = 1 - (23 / 4 * 16 + 8) / 512.0f; // the white tile
    auto at = [&](float along, float up) {
        return Vtx{c.x + (c.alongX ? along : deep), up, c.z + (c.alongX ? deep : along), u, tv, col[0], col[1], col[2], 255};
    };
    v[n++] = at(a0, y0); v[n++] = at(a1, y0); v[n++] = at(a1, y1);
    v[n++] = at(a0, y0); v[n++] = at(a1, y1); v[n++] = at(a0, y1);
}
// 16 x 16 pixels per block like the block textures, plus purple bits drifting in from both sides
static void paintPortal(Vtx *v, const PortalCell &c, float time) {
    static const u8 shade[5][3] = {{48,4,112}, {76,10,150}, {104,24,186}, {140,52,220}, {188,112,248}};
    int n = c.start;
    const float base = c.alongX ? c.x : c.z, px = 1.0f / PORTALN;
    for (int i = 0; i < PORTALN; i++)
        for (int j = 0; j < PORTALN; j++) {
            float a = base + (i + 0.5f) * px, up = c.y + (j + 0.5f) * px;
            float one = sinf(a * 5.2f + 2.4f * sinf(up * 3.3f + time * 1.1f) + time * 0.8f);
            float two = sinf(up * 6.1f - time * 1.7f + 2.0f * sinf(a * 4.3f - time * 0.9f));
            float grain = rnd((int)(a * PORTALN), (int)(up * PORTALN), 9) - 0.5f; // speckles
            int k = (int)((0.5f + (one + two) * 0.25f + grain * 0.35f) * 5);
            k = k < 0 ? 0 : k > 4 ? 4 : k;
            portalQuad(v, n, c, i * px, c.y + j * px, (i + 1) * px, c.y + (j + 1) * px, 0.5f, shade[k]);
        }
    for (int i = 0; i < BITS; i++) {
        unsigned seed = c.x * 31 + c.y * 17 + c.z * 13 + i;
        float life = fmodf(time * 0.45f + rnd(seed, i, 3), 1.0f); // 0 far out, 1 back in the portal
        float side = i % 2 ? 1 : -1;
        float deep = 0.5f + side * (1 - life) * 0.8f;
        float a = rnd(seed, i, 4) * 1.3f - 0.15f, up = c.y + rnd(seed, i, 5) + sinf(time * 2 + i) * 0.12f;
        const u8 *col = shade[i % 2 ? 4 : 3];
        portalQuad(v, n, c, a, up, a + px, up + px, deep, col);
    }
}
// ores: some natural stone holds one. Picked from the world seed, so nothing new has to be saved
// (placed stone is marked in "off", so ores can't be farmed)
enum { NOORE, COAL_ORE, IRON_ORE, GOLD_ORE, REDSTONE_ORE, LAPIS_ORE, EMERALD_ORE, DIAMOND_ORE };
static unsigned oreSeed = 0;
// an open spot with natural stone somewhere over it is inside a cave
static bool inCave(int x, int y, int z) {
    if (x < 0 || z < 0 || x >= W || z >= D || y < 0 || isCube(get(x, y, z))) return false;
    for (int k = y + 1; k < H; k++)
        if (map[x][k][z] == STONE && !off[x][k][z]) return true;
    return false;
}
static int oreAt(int x, int y, int z) {
    if (inNether || y <= 0 || y >= H || x < 0 || z < 0 || x >= W || z >= D || map[x][y][z] != STONE || off[x][y][z]) return NOORE;
    // ores show only on rock that faces into a cave, never on open hillsides
    if (!inCave(x + 1, y, z) && !inCave(x - 1, y, z) && !inCave(x, y + 1, z) && !inCave(x, y - 1, z) && !inCave(x, y, z + 1) && !inCave(x, y, z - 1)) return NOORE;
    float r = rnd(x * 31 + y, z * 17 + y * 7, oreSeed + 91);
    const float upTo[7] = {0.05f, 0.08f, 0.10f, 0.12f, 0.14f, 0.15f, 0.19f};
    for (int i = 0; i < 7; i++)
        if (r < upTo[i]) return i + 1;
    return NOORE;
}
// little colored chunks just above one face of a stone block. 255 = they glow in the dark
static void oreSpots(Vtx *v, int &n, int ore, const int *cell, int axis, int dir) {
    const u8 rgb[7][3] = {{52, 50, 56}, {232, 176, 140}, {255, 214, 40}, {255, 30, 30}, {40, 90, 255}, {30, 240, 90}, {90, 240, 255}};
    const int spot[6][4] = {{2, 3, 3, 2}, {10, 2, 2, 3}, {6, 6, 3, 3}, {12, 8, 2, 2}, {2, 11, 3, 2}, {9, 12, 3, 2}}; // in 1/16ths
    const float u = (23 % 4 * 16 + 8) / 64.0f, tv = 1 - (23 / 4 * 16 + 8) / 512.0f; // the white tile
    const int uv[6][2] = {{0, 0}, {1, 0}, {1, 1}, {0, 0}, {1, 1}, {0, 1}};
    const int a1 = (axis + 1) % 3, a2 = (axis + 2) % 3;
    const u8 *c = rgb[ore - 1];
    for (const auto &s : spot)
        for (int q = 0; q < 6; q++) {
            float p[3] = {(float)cell[0], (float)cell[1], (float)cell[2]};
            p[axis] += dir ? 1.004f : -0.004f;
            p[a1] += (s[0] + uv[q][0] * s[2]) / 16.0f;
            p[a2] += (s[1] + uv[q][1] * s[3]) / 16.0f;
            v[n++] = {p[0], p[1], p[2], u, tv, c[0], c[1], c[2], 255};
        }
}
// defined in stations.h, which is included further down
static int stationAt(int x, int y, int z);
static void stationFace(Vtx *v, int &n, int kind, const int *cell, int axis, int dir);
static int railAt(int x, int y, int z); // rails.h
static void railMesh(Vtx *v, int &n, int max, int x, int y, int z, u8 lit);
static int decoAt(int x, int y, int z); // deco.h
static void decoMesh(Vtx *v, int &n, int max, int x, int y, int z, u8 lit);
// A glow berry vine like Minecraft's: thick green leaves, and only the orange berries shine.
// The curve depends on the height in the world, so the blocks of one vine join up.
static void glowVine(Vtx *v, int &n, int x, int y, int z, bool end, int max, u8 lamp) {
    const float u = (23 % 4 * 16 + 8) / 64.0f, tv = 1 - (23 / 4 * 16 + 8) / 512.0f; // the white tile
    const float phase = rnd(x, z, 71) * 6.28f, bend = 0.02f + rnd(x, z, 72) * 0.03f;
    const float midX = x + 0.3f + rnd(x, z, 73) * 0.4f, midZ = z + 0.3f + rnd(x, z, 74) * 0.4f;
    const u8 lit = lamp > 70 ? lamp : 70; // the leaves only catch a little of the berries' light
    auto curve = [&](float h, float &px, float &pz) {
        px = midX + sinf(h * 1.9f + phase) * bend;
        pz = midZ + cosf(h * 1.3f + phase) * bend;
    };
    auto quad = [&](const Vtx &a, const Vtx &b, const Vtx &c, const Vtx &d) {
        if (n + 6 > max) return;
        v[n++] = a; v[n++] = b; v[n++] = c; v[n++] = a; v[n++] = c; v[n++] = d;
    };
    for (int i = 0; i < 4; i++) { // the stem
        float h1 = y + 1 - i * 0.25f, h0 = h1 - 0.25f, ax, az, bx, bz;
        if (end && i == 3) h0 += 0.12f;
        curve(h1, ax, az);
        curve(h0, bx, bz);
        quad({ax - 0.025f, h1, az, u, tv, 92, 104, 34, lit}, {ax + 0.025f, h1, az, u, tv, 92, 104, 34, lit},
             {bx + 0.025f, h0, bz, u, tv, 92, 104, 34, lit}, {bx - 0.025f, h0, bz, u, tv, 92, 104, 34, lit});
    }
    static const u8 green[4][3] = {{74, 112, 30}, {104, 142, 36}, {136, 166, 44}, {168, 184, 56}};
    for (int j = 0; j < 3; j++) { // bunches of broad pointed leaves
        const int k = y * 3 - j;
        const float cy = y + 0.86f - j * 0.333f;
        float cx, cz;
        curve(cy, cx, cz);
        float size = 0.40f + rnd(x + k, z, 75) * 0.18f; // fat bunches, up to about a block wide
        if (end && j == 2) size *= 0.55f;
        for (int e = 0; e < 6; e++) {
            const float turn = k * 0.8f + e * 1.047f + phase, dx = cosf(turn), dz = sinf(turn), w = size * 0.34f;
            const u8 *c = green[(int)(rnd(x + e, z + k, 76) * 3.99f)];
            const float low = (e % 2) * 0.13f - 0.03f, mx = cx + dx * size * 0.55f, mz = cz + dz * size * 0.55f;
            quad({cx, cy + 0.05f - low, cz, u, tv, 92, 104, 34, lit},
                 {mx - dz * w, cy + 0.02f - low, mz + dx * w, u, tv, c[0], c[1], c[2], lit},
                 {cx + dx * size, cy - 0.14f - low, cz + dz * size, u, tv, c[0], c[1], c[2], lit},
                 {mx + dz * w, cy - 0.11f - low, mz - dx * w, u, tv, (u8)(c[0] * 3 / 4), (u8)(c[1] * 3 / 4), (u8)(c[2] * 3 / 4), lit});
        }
    }
    for (int i = 0; i < 2; i++) { // berries: little glowing cubes poking out of the leaves
        if (rnd(x + i * 5, z + y * 7, 77) > 0.4f) continue;
        const float turn = phase + y * 2.1f + i * 3.1f, h = y + 0.6f - i * 0.45f;
        float cx, cz;
        curve(h, cx, cz);
        cx += cosf(turn) * 0.34f, cz += sinf(turn) * 0.34f;
        const float s = 0.085f;
        for (int side = 0; side < 2; side++) {
            const float ax = side ? 0 : s, az = side ? s : 0;
            quad({cx - ax, h + s, cz - az, u, tv, 255, 214, 80, 255}, {cx + ax, h + s, cz + az, u, tv, 255, 214, 80, 255},
                 {cx + ax, h - s, cz + az, u, tv, 255, 126, 20, 255}, {cx - ax, h - s, cz - az, u, tv, 255, 126, 20, 255});
        }
    }
}
static int mesh(Vtx *v, int &solid, const int *from = nullptr, const int *to = nullptr, int max = MAXV) {
    int n = 0, torches = 0, at[64][3];
    if (!from) swayCount = portalCount = fallCount = 0;
    for (int x = 0; x < W; x++)
    for (int y = 0; y < H; y++)
    for (int z = 0; z < D; z++)
        if ((map[x][y][z] == TORCH || map[x][y][z] == LANTERN || map[x][y][z] == CANDLE || map[x][y][z] == NEWBLOCK + 8 || map[x][y][z] == NEWBLOCK + 9 || (map[x][y][z] >= MCFIRST + 10 && map[x][y][z] <= MCFIRST + 12) || map[x][y][z] == MCFIRST + 18 || (map[x][y][z] >= MCFIRST + 50 && map[x][y][z] <= MCFIRST + 52)) && !off[x][y][z] && torches < 64) { at[torches][0] = x; at[torches][1] = y; at[torches][2] = z; torches++; }
    static u8 lightMap[W][H][D];
    bool mapped = false;
    auto glow = [&](int x, int y, int z) -> u8 { // torchlight reaching a cell
        if (mapped && x >= 0 && y >= 0 && z >= 0 && x < W && y < H && z < D) return lightMap[x][y][z];
        float best = 0;
        for (int i = 0; i < torches; i++) {
            float dx = x - at[i][0], dy = y - at[i][1], dz = z - at[i][2];
            bool lamp = map[at[i][0]][at[i][1]][at[i][2]] == LANTERN; // lanterns reach further
            float g = 1 - sqrtf(dx * dx + dy * dy + dz * dz) / (lamp ? 9 : 7);
            if (lamp) g = g * 1.25f > 1 ? 1 : g * 1.25f;
            if (g > best) best = g;
        }
        return (u8)(best * 255);
    };
    if (!from) { // only the cells each torch can reach
        memset(lightMap, 0, sizeof(lightMap));
        for (int i = 0; i < torches; i++)
            for (int x = at[i][0] - 9 > 0 ? at[i][0] - 9 : 0; x <= at[i][0] + 9 && x < W; x++)
            for (int y = at[i][1] - 9 > 0 ? at[i][1] - 9 : 0; y <= at[i][1] + 9 && y < H; y++)
            for (int z = at[i][2] - 9 > 0 ? at[i][2] - 9 : 0; z <= at[i][2] + 9 && z < D; z++) {
                const float dx = x - at[i][0], dy = y - at[i][1], dz = z - at[i][2];
                const bool lamp = map[at[i][0]][at[i][1]][at[i][2]] == LANTERN;
                float g = 1 - sqrtf(dx * dx + dy * dy + dz * dz) / (lamp ? 9 : 7);
                if (lamp) g = g * 1.25f > 1 ? 1 : g * 1.25f;
                if (g > 0 && (u8)(g * 255) > lightMap[x][y][z]) lightMap[x][y][z] = (u8)(g * 255);
            }
        mapped = true;
    }
    // blocks that completely cover what is behind them
    bool hides[TYPES];
    for (int i = 0; i < TYPES; i++) hides[i] = isCube(i) && i != GLASS && !isStained(i);
    for (int pass = 0; pass < 2; pass++) {
    if (pass == 1) solid = n;
    for (int x = from ? from[0] : 0; x < (to ? to[0] : W); x++)
    for (int y = from ? from[1] : 0; y < (to ? to[1] : H); y++)
    for (int z = from ? from[2] : 0; z < (to ? to[2] : D); z++) {
        int t = map[x][y][z];
        if (pass == 0 && t == WATER && off[x][y][z] == 1 && get(x, y + 1, z) == AIR) { // lily pad, some with a flower
            const float u = (23 % 4 * 16 + 8) / 64.0f, tv = 1 - (23 / 4 * 16 + 8) / 512.0f; // the white tile
            u8 lit = glow(x, y + 1, z);
            auto flat = [&](float mx, float mz, float r, float h, u8 cr, u8 cg, u8 cb) {
                for (int i = 0; i < 7 && n + 3 <= max; i++) { // one slice is left out for the notch
                    float a = i * 0.785f, b = a + 0.785f;
                    v[n++] = {mx, y + h, mz, u, tv, cr, cg, cb, lit};
                    v[n++] = {mx + cosf(a) * r, y + h, mz + sinf(a) * r, u, tv, cr, cg, cb, lit};
                    v[n++] = {mx + cosf(b) * r, y + h, mz + sinf(b) * r, u, tv, cr, cg, cb, lit};
                }
            };
            flat(x + 0.5f, z + 0.5f, 0.42f, 1.01f, 46, 122, 40);
            if (rnd(x, z, 78) < 0.35f) flat(x + 0.5f, z + 0.5f, 0.16f, 1.05f, 250, 130, 190);
        }
        if (pass == 0 && !t && off[x][y][z] == 3 && solidAt(x, y + 1, z)) { // pointed rock on the ceiling
            const float u = (23 % 4 * 16 + 8) / 64.0f, tv = 1 - (23 / 4 * 16 + 8) / 512.0f;
            u8 lit = glow(x, y, z);
            const float cx[4] = {.2f, .8f, .8f, .2f}, cz[4] = {.2f, .2f, .8f, .8f};
            const float tip = y - 0.2f - rnd(x, z, 79) * 0.8f;
            for (int i = 0; i < 4 && n + 3 <= max; i++) {
                const int j = (i + 1) % 4, k = i % 2 ? 80 : 100;
                const u8 r = 176 * k / 100, g = 108 * k / 100, b = 72 * k / 100;
                v[n++] = {x + cx[i], y + 1.0f, z + cz[i], u, tv, r, g, b, lit};
                v[n++] = {x + cx[j], y + 1.0f, z + cz[j], u, tv, r, g, b, lit};
                v[n++] = {x + 0.5f, tip, z + 0.5f, u, tv, r, g, b, lit};
            }
        }
        if (pass == 0 && !from && t == WATER && (get(x, y - 1, z) == WATER || get(x, y + 1, z) == WATER)) {
            const float u = (23 % 4 * 16 + 8) / 64.0f, tv = 1 - (23 / 4 * 16 + 8) / 512.0f; // the white tile
            const int side[4][2] = {{0, -1}, {1, 0}, {0, 1}, {-1, 0}};
            for (int f = 0; f < 4; f++) {
                int dx = side[f][0], dz = side[f][1];
                if (get(x + dx, y, z + dz) != AIR) continue; // only where the fall can be seen
                u8 lit = glow(x + dx, y, z + dz);
                auto quad = [&](float a, float wide, float hi, float lo, u8 r, u8 g, u8 b) {
                    auto at3 = [&](float along, float h) {
                        float px = dx ? x + 0.5f + dx * 0.515f : x + along;
                        float pz = dz ? z + 0.5f + dz * 0.515f : z + along;
                        return Vtx{px, h, pz, u, tv, r, g, b, lit};
                    };
                    v[n++] = at3(a, hi); v[n++] = at3(a + wide, hi); v[n++] = at3(a + wide, lo);
                    v[n++] = at3(a, hi); v[n++] = at3(a + wide, lo); v[n++] = at3(a, lo);
                };
                for (int k = 0; k < 3 && fallCount < MAXFALL && n + 6 <= max; k++) {
                    fall[fallCount++] = {n, y + 1.0f, rnd(x * 3 + k, z * 3 + f, 91)}; // same phase down a column
                    quad(0.08f + k * 0.33f, k == 1 ? 0.14f : 0.08f, y + 1.0f, y + 0.65f, 180, 225, 255);
                }
                if (get(x + dx, y - 1, z + dz) != AIR && n + 6 <= max) quad(0, 1, y + 0.18f, y, 235, 248, 255); // foam
            }
        }
        if (!t || (t == WATER) != (pass == 1)) continue;
        // buried on all six sides: nothing to draw, so don't check it face by face
        if (!from && isCube(t) && x > 0 && y > 0 && z > 0 && x < W - 1 && y < H - 1 && z < D - 1 &&
            hides[map[x - 1][y][z]] && hides[map[x + 1][y][z]] && hides[map[x][y - 1][z]] &&
            hides[map[x][y + 1][z]] && hides[map[x][y][z - 1]] && hides[map[x][y][z + 1]]) continue;
        if (t == PORTAL) { // a thin glowing sheet of pixels
            if (n + PORTALV > max) continue;
            PortalCell cell = {n, x, y, z, get(x - 1, y, z) == PORTAL || get(x + 1, y, z) == PORTAL};
            paintPortal(v, cell, (osGetTime() % 600000) / 1000.0f);
            if (!from && portalCount < MAXPORTAL) portalCells[portalCount++] = cell; // these keep moving
            n += PORTALV;
            continue;
        }
        if (isCoral(t)) { // flat branches turned three ways, so it looks bushy
            const float branch[6][4] = {{0, 0, 0, .4f}, {0, .18f, -.34f, .55f}, {0, .28f, .32f, .66f},
                                        {0, .38f, .05f, .9f}, {-.2f, .41f, -.22f, .76f}, {.18f, .5f, .4f, .5f}};
            const int *col = newBlocks[32 + t - CORAL].rgb;
            const float u = (23 % 4 * 16 + 8) / 64.0f, tv = 1 - (23 / 4 * 16 + 8) / 512.0f; // the white tile
            u8 lit = glow(x, y, z);
            float turned = rnd(x, z, 77) * 3.14f;
            for (int side = 0; side < 3; side++) {
                float ax = cosf(turned + side * 1.047f), az = sinf(turned + side * 1.047f);
                for (auto &b : branch) {
                    if (n + 6 > max) break;
                    auto at3 = [&](float along, float up, int light) {
                        return Vtx{x + 0.5f + ax * along, y + up, z + 0.5f + az * along, u, tv,
                                   (u8)(col[0] * light / 100), (u8)(col[1] * light / 100), (u8)(col[2] * light / 100), lit};
                    };
                    Vtx q0 = at3(b[0] - .07f, b[1], 70), q1 = at3(b[0] + .07f, b[1], 70),
                        q2 = at3(b[2] + .045f, b[3], 100), q3 = at3(b[2] - .045f, b[3], 100);
                    v[n++] = q0; v[n++] = q1; v[n++] = q2; v[n++] = q0; v[n++] = q2; v[n++] = q3;
                }
            }
            continue;
        }
        if (t == VINES && off[x][y][z] == 1) { // glowing vine
            const int first = n;
            glowVine(v, n, x, y, z, get(x, y - 1, z) != VINES, max, glow(x, y, z));
            for (int k = first; !from && k < n; k++) addSway(k, v[k], 0.06f); // wavy, a little more than the leaves
            continue;
        }
        if (t == VINES) { // flat leafy strands, like Minecraft's
            static const char *art[8] = {".ab..c..", "abb..bc.", ".a..abb.", ".bc..a..", "abba.b..", ".a..abc.", "..c..bb.", ".bb..a.."};
            static const u8 green[3][3] = {{38,92,28}, {60,128,38}, {96,164,52}};
            const float u = (23 % 4 * 16 + 8) / 64.0f, tv = 1 - (23 / 4 * 16 + 8) / 512.0f; // the white tile
            u8 lit = glow(x, y, z);
            bool wall[4] = {solidAt(x, y, z - 1), solidAt(x + 1, y, z), solidAt(x, y, z + 1), solidAt(x - 1, y, z)};
            for (int up = y + 1; up < H && !wall[0] && !wall[1] && !wall[2] && !wall[3] && map[x][up][z] == VINES; up++) {
                wall[0] = solidAt(x, up, z - 1); wall[1] = solidAt(x + 1, up, z); // hang the same way as higher up
                wall[2] = solidAt(x, up, z + 1); wall[3] = solidAt(x - 1, up, z);
            }
            bool loose = !wall[0] && !wall[1] && !wall[2] && !wall[3]; // under leaves: two crossed strands
            bool end = get(x, y - 1, z) != VINES;
            for (int side = 0; side < (loose ? 2 : 4); side++) {
                if (!loose && !wall[side]) continue;
                int shift = (int)(rnd(x + side, z + y * 3, 61) * 7.99f);
                for (int r = 0; r < 8; r++) // r counts down from the top
                    for (int c = 0; c < 8; c++) {
                        char k = art[r][(c + shift) % 8];
                        if (k == '.' || (end && r > 4 + (int)(rnd(x * 8 + c, z + side, 62) * 3.99f))) continue;
                        if (n + 6 > max) break;
                        auto at3 = [&](int i, int j) {
                            float a = i / 8.0f, h = y + 1 - j / 8.0f, px = x + a, pz = z + a;
                            if (loose) { if (side) pz = z + 1 - a; }
                            else if (side == 0) pz = z + 0.04f;
                            else if (side == 2) pz = z + 0.96f;
                            else px = x + (side == 1 ? 0.96f : 0.04f);
                            const u8 *g = green[k - 'a'];
                            return Vtx{px, h, pz, u, tv, g[0], g[1], g[2], lit};
                        };
                        const int q[6][2] = {{0, 0}, {1, 0}, {1, 1}, {0, 0}, {1, 1}, {0, 1}};
                        for (auto &p : q) {
                            v[n++] = at3(c + p[0], r + p[1]);
                            if (!from && loose) addSway(n - 1, v[n - 1], 0.045f); // the same sway as the leaves above
                        }
                    }
                if (rnd(x * 5 + side, z * 7 + y, 63) > 0.66f) continue;
                int fr = 1 + (int)(rnd(x + y, z + side, 64) * 3.99f), fc = (int)(rnd(x + side, z + y, 65) * 7.99f);
                for (int k = 0; k < 8 && art[fr][(fc + shift) % 8] == '.'; k++) fc = (fc + 1) % 8; // sit it on a leaf
                bool pink = rnd(x + z, y + side, 66) < 0.6f;
                const u8 petal[3] = {255, (u8)(pink ? 150 : 244), (u8)(pink ? 196 : 250)}, heart[3] = {255, 214, 60};
                const int at[5][2] = {{0, -1}, {-1, 0}, {1, 0}, {0, 1}, {0, 0}};
                for (int face = -1; face <= 1; face += 2) // just in front of the leaves, on both sides
                    for (int k = 0; k < 5; k++) {
                        if (n + 6 > max) break;
                        const u8 *col = k == 4 ? heart : petal;
                        auto dot = [&](int i, int j) {
                            const float size = 0.04f;
                            float a = (fc + 0.5f) / 8 + (at[k][0] + i - 0.5f) * size;
                            float h = y + 1 - (fr + 0.5f) / 8 - (at[k][1] + j - 0.5f) * size;
                            float px = x + a, pz = z + a, out = face * 0.012f;
                            if (loose) { if (side) { pz = z + 1 - a; px += out; } else px -= out; pz += out; }
                            else if (side == 0) pz = z + 0.04f + out;
                            else if (side == 2) pz = z + 0.96f + out;
                            else px = x + (side == 1 ? 0.96f : 0.04f) + out;
                            return Vtx{px, h, pz, u, tv, col[0], col[1], col[2], lit};
                        };
                        const int q[6][2] = {{0, 0}, {1, 0}, {1, 1}, {0, 0}, {1, 1}, {0, 1}};
                        for (auto &p : q) {
                            v[n++] = dot(p[0], p[1]);
                            if (!from && loose) addSway(n - 1, v[n - 1], 0.045f);
                        }
                    }
            }
            continue;
        }
        // seagrass is drawn with the solid blocks, so the water is painted over it
        if ((t >= BED || t == TORCH) && !isCube(t) && !isCrop(t) && t != SEAGRASS && t != BLOOM) { // furniture made of small boxes
            u8 lit = glow(x, y, z);
            auto box = [&](float x0, float y0, float z0, float x1, float y1, float z1, int tile) {
                const float lo[3] = {x0, y0, z0}, hi[3] = {x1, y1, z1};
                const int uv[6][2] = {{0, 0}, {1, 0}, {1, 1}, {0, 0}, {1, 1}, {0, 1}};
                for (int f = 0; f < 6; f++) {
                    int axis = f / 2, a1 = (axis + 1) % 3, a2 = (axis + 2) % 3;
                    u8 light = axis == 1 ? (f & 1 ? 255 : 140) : axis == 0 ? 205 : 175;
                    if (n + 6 > max) return;
                    for (int q = 0; q < 6; q++) {
                        float pt[3] = {(float)x, (float)y, (float)z};
                        pt[axis] += (f & 1) ? hi[axis] : lo[axis];
                        pt[a1] += uv[q][0] ? hi[a1] : lo[a1];
                        pt[a2] += uv[q][1] ? hi[a2] : lo[a2];
                        v[n++] = {pt[0], pt[1], pt[2], (tile % 4 * 16 + 0.01f + uv[q][0] * 15.98f) / 64,
                                  1 - (tile / 4 * 16 + 0.01f + uv[q][1] * 15.98f) / 512, light, light, light, lit};
                    }
                }
            };
            int dir = facing(x, y, z);
            bool on = !off[x][y][z];
            auto part = [&](float x0, float y0, float z0, float x1, float y1, float z1, int tile) {
                if (dir == 0) box(x0, y0, z0, x1, y1, z1, tile);
                else if (dir == 1) box(z0, y0, x0, z1, y1, x1, tile);
                else if (dir == 2) box(1 - x1, y0, 1 - z1, 1 - x0, y1, 1 - z0, tile);
                else box(1 - z1, y0, x0, 1 - z0, y1, x1, tile);
            };
            // tiles: 0 green, 3 dark metal, 4 bark, 5 blossom, 7 planks, 8 pale, 13 blue, 14 pink, 15 white
            if (t == TORCH) { // wooden stick with a glowing flame
                box(0.43f, 0, 0.43f, 0.57f, 0.55f, 0.57f, 4);
                box(0.4f, 0.55f, 0.4f, 0.6f, 0.72f, 0.6f, 19);
                box(0.45f, 0.72f, 0.45f, 0.55f, 0.82f, 0.55f, 19);
            } else if (isDoor(t)) { // off = 1 means open
                bool upper = isDoor(get(x, y - 1, z)), alongX = solidAt(x - 1, y, z) || solidAt(x + 1, y, z);
                auto leaf = [&](float a0, float y0, float b0, float a1, float y1, float b1, int tile) {
                    if (alongX == on) box(a0, y0, b0, a1, y1, b1, tile); // open doors swing a quarter turn
                    else box(b0, y0, a0, b1, y1, a1, tile);
                };
                leaf(0, 0, 0.02f, 1, 1, 0.16f, t == DOORP ? (upper ? 54 : 49) : 7);
                if (!upper) leaf(0.76f, 0.82f, 0, 0.88f, 0.94f, 0.19f, 3);  // knob
                else if (t == DOOR) leaf(0.25f, 0.3f, 0, 0.75f, 0.75f, 0.18f, 15);         // little window
            } else if (t == FENCEP) { // post with two rails that reach the next fence
                box(0.38f, 0, 0.38f, 0.62f, 1, 0.62f, 49);
                bool west = get(x - 1, y, z) == FENCEP, east = get(x + 1, y, z) == FENCEP,
                     back = get(x, y, z - 1) == FENCEP, front = get(x, y, z + 1) == FENCEP;
                for (float ry : {0.35f, 0.7f}) {
                    if (west) box(0, ry, 0.45f, 0.38f, ry + 0.14f, 0.55f, 49);
                    if (east) box(0.62f, ry, 0.45f, 1, ry + 0.14f, 0.55f, 49);
                    if (back) box(0.45f, ry, 0, 0.55f, ry + 0.14f, 0.38f, 49);
                    if (front) box(0.45f, ry, 0.62f, 0.55f, ry + 0.14f, 1, 49);
                }
            } else if (t == CHEST) {
                part(0.08f, 0, 0.12f, 0.92f, 0.45f, 0.88f, 7);
                part(0.06f, 0.45f, 0.1f, 0.94f, 0.66f, 0.9f, 4);            // lid
                part(0.43f, 0.32f, 0.88f, 0.57f, 0.54f, 0.93f, 3);          // latch
            } else if (t == BED) {
                // off: 0 = short bed (no room for two), 1..4 = foot half, 5..8 = head half. local +z points to the head
                const int o = off[x][y][z];
                dir = o ? (o - 1) & 3 : (facing(x, y, z) + 2) & 3;
                auto cloth = [&](float x0, float y0, float z0, float x1, float y1, float z1, int r, int g, int b) {
                    const int from = n;
                    part(x0, y0, z0, x1, y1, z1, 23); // the white tile, tinted
                    for (int i = from; i < n; i++) v[i].r = v[i].r * r / 255, v[i].g = v[i].g * g / 255, v[i].b = v[i].b * b / 255;
                };
                auto half = [&](bool head, float from, float len) { // one half, squeezed into from..from+len
                    auto Z = [&](float t) { return from + t * len; };
                    const float leg = head ? 0.81f : 0;
                    part(0, 0, Z(leg), 0.19f, 0.19f, Z(leg + 0.19f), 4);
                    part(0.81f, 0, Z(leg), 1, 0.19f, Z(leg + 0.19f), 4);
                    part(0, 0.19f, Z(0), 1, 0.31f, Z(1), 7); // wooden frame
                    cloth(0, 0.31f, Z(0), 1, 0.56f, Z(head ? 0.4f : 1), 176, 38, 38); // red blanket
                    if (head) {
                        cloth(0, 0.31f, Z(0.4f), 1, 0.56f, Z(1), 232, 232, 228);         // sheet
                        cloth(0.14f, 0.56f, Z(0.52f), 0.86f, 0.65f, Z(0.92f), 255, 255, 255); // pillow
                    }
                };
                if (o) half(o > 4, 0, 1);
                else half(false, 0, 0.5f), half(true, 0.5f, 0.5f);
            } else if (t == RUG && railAt(x, y, z)) {
                railMesh(v, n, max, x, y, z, lit);
            } else if (t == RUG && off[x][y][z] >= 40 && off[x][y][z] < 64) { // wall flag: 6 countries x 4 walls
                const int kind = (off[x][y][z] - 40) / 4, dir = (off[x][y][z] - 40) % 4;
                const int dx = dir == 1 ? 1 : dir == 3 ? -1 : 0, dz = dir == 0 ? 1 : dir == 2 ? -1 : 0;
                const float u = (23 % 4 * 16 + 8) / 64.0f, tv = 1 - (23 / 4 * 16 + 8) / 512.0f; // the white tile
                auto color = [&](int i, int j) -> int { // 24 x 16 pixels, j = 0 is the top
                    const int red = 0xC8102E, white = 0xFFFFFF, blue = 0x0038A8, gold = 0xFFD100;
                    switch (kind) {
                    case 0: // Philippines
                        if (i < 14 - abs(2 * j - 15) * 14 / 16) {
                            const int a = i - 4, b = 2 * j - 15;
                            return (4 * a * a + b * b <= 20) || (i <= 1 && (j == 2 || j == 13)) || (i == 11 && (j == 7 || j == 8)) ? gold : white;
                        }
                        return j < 8 ? blue : red;
                    case 1: // USA
                        if (i < 11 && j < 8) return i % 2 == 1 && j % 2 == 1 ? white : 0x0A3161;
                        return (j * 13 / 16) % 2 ? white : red;
                    case 2: return (2 * i - 23) * (2 * i - 23) + (2 * j - 15) * (2 * j - 15) <= 92 ? 0xBC002D : white; // Japan
                    case 3: return j < 5 ? 0x111111 : j < 11 ? 0xDD0000 : gold; // Germany
                    case 4: return j < 5 ? white : j < 11 ? blue : red; // Russia
                    default: return j < 5 ? 0xAE1C28 : j < 11 ? white : 0x21468B; // Netherlands
                    }
                };
                auto corner = [&](float a, float b, int c) { // a across, b down, both in pixels
                    const float side = a / 24.0f * 0.9f - 0.45f;
                    return Vtx{x + 0.5f + dx * 0.47f + dz * side, y + 0.8f - b / 16.0f * 0.6f, z + 0.5f + dz * 0.47f - dx * side, u, tv,
                               (u8)(c >> 16), (u8)(c >> 8), (u8)c, lit};
                };
                for (int j = 0; j < 16; j++)
                    for (int i = 0, e; i < 24; i = e) {
                        const int c = color(i, j);
                        for (e = i + 1; e < 24 && color(e, j) == c; e++) {}
                        if (n + 12 > max) break;
                        const Vtx q0 = corner(i, j + 1, c), q1 = corner(e, j + 1, c), q2 = corner(e, j, c), q3 = corner(i, j, c);
                        const Vtx both[12] = {q0, q1, q2, q0, q2, q3, q0, q2, q1, q0, q3, q2}; // seen from either side
                        for (const Vtx &q : both) v[n++] = q;
                    }
            } else if (t == RUG && decoAt(x, y, z)) {
                decoMesh(v, n, max, x, y, z, lit);
            } else if (t == RUG) {
                box(0, 0, 0, 1, 0.06f, 1, 14);
            } else if (t == TABLE || t == CHAIR) { // four legs and a top
                float h = t == TABLE ? 0.88f : 0.4f;
                for (int i = 0; i < 4; i++) {
                    float lx = i % 2 ? 0.75f : 0.13f, lz = i / 2 ? 0.75f : 0.13f;
                    box(lx, 0, lz, lx + 0.12f, h, lz + 0.12f, 7);
                }
                float e = t == TABLE ? 0 : 0.1f;
                box(e, h, e, 1 - e, h + 0.12f, 1 - e, 7);
                if (t == CHAIR) part(0.1f, 0.52f, 0.1f, 0.9f, 1, 0.22f, 7);
            } else if (t == STOOL) { // pink cushion
                for (int i = 0; i < 4; i++) {
                    float lx = i % 2 ? 0.72f : 0.16f, lz = i / 2 ? 0.72f : 0.16f;
                    box(lx, 0, lz, lx + 0.12f, 0.38f, lz + 0.12f, 4);
                }
                box(0.12f, 0.38f, 0.12f, 0.88f, 0.46f, 0.88f, 7);
                box(0.15f, 0.46f, 0.15f, 0.85f, 0.6f, 0.85f, 14);
            } else if (t == DRESSER) {
                part(0, 0, 0, 1, 0.9f, 0.9f, 7);
                part(0, 0.9f, 0, 1, 1, 1, 4);
                for (int i = 0; i < 2; i++) { // drawers and knobs
                    float dy = 0.08f + i * 0.41f;
                    part(0.08f, dy, 0.9f, 0.92f, dy + 0.34f, 0.93f, 4);
                    part(0.11f, dy + 0.03f, 0.93f, 0.89f, dy + 0.31f, 0.95f, 7);
                    part(0.44f, dy + 0.13f, 0.95f, 0.56f, dy + 0.21f, 1, 3);
                }
            } else if (t == SHELF) { // bookshelf
                part(0, 0, 0, 0.08f, 1, 0.45f, 4);
                part(0.92f, 0, 0, 1, 1, 0.45f, 4);
                const int cover[5] = {14, 13, 15, 0, 5};
                for (int level = 0; level < 2; level++) {
                    float base = level * 0.5f;
                    part(0.08f, base, 0, 0.92f, base + 0.08f, 0.45f, 7);
                    for (int i = 0; i < 5; i++) {
                        float bx = 0.1f + i * 0.16f, tall = 0.26f + (i + level) % 3 * 0.05f;
                        part(bx, base + 0.08f, 0.05f, bx + 0.13f, base + 0.08f + tall, 0.35f, cover[(i + level * 2) % 5]);
                    }
                }
            } else if (t == POT) { // white pot with blossoms
                box(0.3f, 0, 0.3f, 0.7f, 0.35f, 0.7f, 15);
                box(0.24f, 0.35f, 0.24f, 0.76f, 0.65f, 0.76f, 0);
                box(0.18f, 0.5f, 0.4f, 0.38f, 0.72f, 0.6f, 5);
                box(0.55f, 0.6f, 0.2f, 0.78f, 0.82f, 0.44f, 5);
                box(0.42f, 0.65f, 0.52f, 0.66f, 0.9f, 0.76f, 5);
            } else if (t == PAINTING) { // framed picture of a blossom hill
                part(0.08f, 0.15f, 0, 0.92f, 0.85f, 0.05f, 4);
                part(0.16f, 0.23f, 0.05f, 0.84f, 0.77f, 0.07f, 8);
                part(0.16f, 0.45f, 0.07f, 0.84f, 0.77f, 0.08f, 13);
                part(0.16f, 0.23f, 0.07f, 0.84f, 0.45f, 0.09f, 0);
                part(0.55f, 0.38f, 0.09f, 0.75f, 0.62f, 0.1f, 5);
            } else if (t == CANDLE) {
                box(0.34f, 0, 0.34f, 0.66f, 0.05f, 0.66f, 3);
                box(0.42f, 0.05f, 0.42f, 0.58f, 0.38f, 0.58f, 15);
                if (on) {
                    lit = 255;
                    box(0.46f, 0.38f, 0.46f, 0.54f, 0.52f, 0.54f, 8); // flame
                }
            } else if (t == LANTERN) { // sits on the floor, or hangs from a ceiling
                bool floor = solidAt(x, y - 1, z) || isTop(get(x, y - 1, z));
                float base = floor ? 0 : 0.14f;
                if (on) lit = 110; // frame catches a little of its own light
                box(0.2f, base, 0.2f, 0.8f, base + 0.09f, 0.8f, 20);
                for (int i = 0; i < 4; i++) {
                    float lx = i % 2 ? 0.72f : 0.22f, lz = i / 2 ? 0.72f : 0.22f;
                    box(lx, base + 0.09f, lz, lx + 0.06f, base + 0.55f, lz + 0.06f, 20);
                }
                box(0.18f, base + 0.55f, 0.18f, 0.82f, base + 0.63f, 0.82f, 20); // roof, two steps
                box(0.3f, base + 0.63f, 0.3f, 0.7f, base + 0.71f, 0.7f, 20);
                if (!floor) { // chain links
                    box(0.45f, base + 0.71f, 0.48f, 0.55f, 0.94f, 0.52f, 20);
                    box(0.48f, 0.9f, 0.45f, 0.52f, 1, 0.55f, 20);
                }
                if (on) lit = 255;
                box(0.25f, base + 0.09f, 0.25f, 0.75f, base + 0.55f, 0.75f, on ? 19 : 3); // glass
            } else if (t >= SOFA) {
                // tiles: 3 steel, 20 black, 21 lilac grey, 22 blue, 23 white, 24 terracotta, 25 honey wood, 26 mahogany
                auto legs = [&](float lo, float hi, float h, float w, int tile) {
                    for (int i = 0; i < 4; i++) {
                        float lx = i % 2 ? hi - w : lo, lz = i / 2 ? hi - w : lo;
                        part(lx, 0, lz, lx + w, h, lz + w, tile);
                    }
                };
                auto glint = [&](float gx, float gy, float z) { // two little reflections on dark glass
                    part(gx, gy, z, gx + 0.05f, gy + 0.05f, z + 0.005f, 23);
                    part(gx + 0.06f, gy + 0.06f, z, gx + 0.09f, gy + 0.09f, z + 0.005f, 23);
                };
                if (t == SOFA) { // lilac grey sofa, side by side ones join up
                    int ex = dir == 0 ? 1 : dir == 2 ? -1 : 0, ez = dir % 2;
                    bool armL = get(x - ex, y, z - ez) != SOFA, armR = get(x + ex, y, z + ez) != SOFA;
                    float l = armL ? 0.17f : 0, r = armR ? 0.83f : 1;
                    legs(0.04f, 0.96f, 0.1f, 0.08f, 26);
                    part(0, 0.1f, 0, 1, 0.3f, 0.9f, 21);                       // base
                    part(l + 0.015f, 0.3f, 0.22f, r - 0.015f, 0.46f, 0.95f, 21); // seat cushion
                    part(0, 0.3f, 0, 1, 0.5f, 0.12f, 21);
                    part(l + 0.02f, 0.47f, 0.08f, r - 0.02f, 0.92f, 0.26f, 21);  // back cushion
                    part(l + 0.07f, 0.92f, 0.1f, r - 0.07f, 0.97f, 0.22f, 21);
                    for (int i = 0; i < 2; i++) {
                        if (!(i ? armR : armL)) continue;
                        float ax = i ? 0.83f : 0;
                        part(ax, 0.3f, 0.02f, ax + 0.17f, 0.64f, 0.93f, 21);
                        part(ax - 0.005f, 0.64f, 0.06f, ax + 0.175f, 0.68f, 0.95f, 23);
                    }
                    if (armL) { // plaid pillow
                        part(0.19f, 0.46f, 0.26f, 0.54f, 0.78f, 0.38f, 24);
                        part(0.34f, 0.46f, 0.38f, 0.39f, 0.78f, 0.385f, 23);
                        part(0.19f, 0.6f, 0.38f, 0.54f, 0.65f, 0.386f, 23);
                    }
                    if (armR) { // blue pillow and a folded throw over the arm
                        part(0.54f, 0.46f, 0.27f, 0.8f, 0.72f, 0.37f, 22);
                        part(0.64f, 0.56f, 0.37f, 0.7f, 0.62f, 0.38f, 23);
                        part(0.82f, 0.68f, 0.3f, 1.01f, 0.72f, 0.72f, 24);
                        part(1.0f, 0.36f, 0.3f, 1.02f, 0.72f, 0.72f, 24);
                        for (int i = 0; i < 2; i++) part(0.82f, 0.721f, 0.36f + i * 0.22f, 1.022f, 0.726f, 0.42f + i * 0.22f, 23);
                    }
                    for (int i = 0; i < 3; i++) part(l + 0.1f + i * (r - l - 0.24f) / 2, 0.8f, 0.26f, l + 0.14f + i * (r - l - 0.24f) / 2, 0.84f, 0.275f, 3); // buttons
                } else if (t == ARMCHAIR) { // wooden frame with blue cushions
                    for (int i = 0; i < 2; i++) {
                        float ax = i ? 0.84f : 0.06f;
                        part(ax, 0, 0.08f, ax + 0.1f, 0.6f, 0.18f, 26);
                        part(ax, 0, 0.82f, ax + 0.1f, 0.6f, 0.92f, 26);
                        part(ax - 0.02f, 0.6f, 0.06f, ax + 0.12f, 0.68f, 0.96f, 26); // armrest
                    }
                    part(0.16f, 0.22f, 0.1f, 0.84f, 0.3f, 0.9f, 26);
                    part(0.16f, 0.3f, 0.2f, 0.84f, 0.48f, 0.93f, 22);
                    part(0.14f, 0.48f, 0.06f, 0.86f, 1.02f, 0.24f, 22);
                    part(0.2f, 1.02f, 0.08f, 0.8f, 1.07f, 0.2f, 22);
                    part(0.28f, 0.48f, 0.24f, 0.72f, 0.78f, 0.36f, 23); // cushion with a flower
                    part(0.45f, 0.58f, 0.36f, 0.55f, 0.68f, 0.37f, 5);
                    part(0.48f, 0.61f, 0.37f, 0.52f, 0.65f, 0.375f, 25);
                } else if (t == ROCKER) { // tall wooden rocking chair
                    for (int i = 0; i < 2; i++) {
                        float lx = i ? 0.78f : 0.14f;
                        part(lx, 0.02f, 0.14f, lx + 0.08f, 0.08f, 0.86f, 26); // curved runner
                        part(lx, 0.06f, 0.02f, lx + 0.08f, 0.13f, 0.16f, 26);
                        part(lx, 0.06f, 0.84f, lx + 0.08f, 0.13f, 0.98f, 26);
                        part(lx, 0.08f, 0.18f, lx + 0.08f, 1.34f, 0.26f, 26);
                        part(lx, 0.08f, 0.72f, lx + 0.08f, 0.66f, 0.8f, 26);
                        part(lx - 0.03f, 0.66f, 0.18f, lx + 0.11f, 0.73f, 0.88f, 26);
                    }
                    part(0.16f, 0.36f, 0.2f, 0.84f, 0.45f, 0.84f, 26);
                    for (int i = 0; i < 4; i++) part(0.25f + i * 0.14f, 0.45f, 0.2f, 0.33f + i * 0.14f, 1.2f, 0.24f, 26); // slats
                    part(0.14f, 1.2f, 0.17f, 0.86f, 1.34f, 0.27f, 26);
                    part(0.2f, 0.45f, 0.24f, 0.8f, 0.55f, 0.82f, 24);  // seat pad
                    part(0.24f, 0.9f, 0.24f, 0.76f, 1.14f, 0.29f, 23); // head cushion
                    part(0.3f, 0.96f, 0.29f, 0.7f, 1.0f, 0.295f, 22);
                    part(0.3f, 1.04f, 0.29f, 0.7f, 1.08f, 0.295f, 22);
                } else if (t == TV) { // flat screen
                    part(0.24f, 0, 0.34f, 0.76f, 0.04f, 0.62f, 20);
                    part(0.45f, 0.04f, 0.44f, 0.55f, 0.18f, 0.48f, 20);
                    part(0, 0.16f, 0.44f, 1, 0.82f, 0.52f, 20);
                    part(0.05f, 0.21f, 0.52f, 0.95f, 0.77f, 0.53f, 26);
                    part(0.06f, 0.22f, 0.53f, 0.94f, 0.76f, 0.535f, 20);
                    glint(0.14f, 0.62f, 0.536f);
                    if (on) {
                        lit = 200; // a sunset on the screen
                        part(0.07f, 0.23f, 0.535f, 0.93f, 0.44f, 0.537f, 24);
                        part(0.07f, 0.44f, 0.535f, 0.93f, 0.75f, 0.537f, 22);
                        part(0.56f, 0.38f, 0.537f, 0.72f, 0.56f, 0.539f, 25);
                        part(0.07f, 0.23f, 0.539f, 0.42f, 0.36f, 0.541f, 26);
                    }
                } else if (t == LOWTABLE) { // white coffee table with a donut
                    legs(0.08f, 0.92f, 0.34f, 0.08f, 25);
                    part(0.12f, 0.12f, 0.2f, 0.88f, 0.16f, 0.8f, 25);
                    box(0, 0.34f, 0.14f, 1, 0.44f, 0.86f, 23);
                    box(0.38f, 0.44f, 0.38f, 0.62f, 0.48f, 0.62f, 25);
                    box(0.38f, 0.48f, 0.38f, 0.62f, 0.52f, 0.46f, 5);
                    box(0.38f, 0.48f, 0.54f, 0.62f, 0.52f, 0.62f, 5);
                    box(0.38f, 0.48f, 0.46f, 0.46f, 0.52f, 0.54f, 5);
                    box(0.54f, 0.48f, 0.46f, 0.62f, 0.52f, 0.54f, 5);
                    box(0.12f, 0.44f, 0.24f, 0.26f, 0.64f, 0.38f, 22); // vase of flowers
                    box(0.17f, 0.64f, 0.29f, 0.21f, 0.76f, 0.33f, 0);
                    box(0.11f, 0.74f, 0.23f, 0.27f, 0.86f, 0.39f, 5);
                    box(0.68f, 0.44f, 0.58f, 0.82f, 0.58f, 0.72f, 24); // mug
                    box(0.2f, 0.16f, 0.3f, 0.6f, 0.21f, 0.6f, 22);     // books underneath
                    box(0.24f, 0.21f, 0.33f, 0.58f, 0.26f, 0.58f, 24);
                } else if (t == CURTAIN) { // striped drapes, tied back
                    part(0, 0.93f, 0.04f, 1, 0.98f, 0.11f, 26);
                    for (int i = 0; i < 2; i++) {
                        for (int k = 0; k < 4; k++) {
                            float sx = (i ? 0.68f : 0) + k * 0.08f;
                            part(sx, 0.42f, 0.02f, sx + 0.08f, 0.93f, k % 2 ? 0.07f : 0.09f, k % 2 ? 23 : 24);
                            float lx = (i ? 0.8f : 0) + k * 0.05f;
                            part(lx, 0, 0.02f, lx + 0.05f, 0.36f, k % 2 ? 0.06f : 0.08f, k % 2 ? 23 : 24);
                        }
                        part(i ? 0.79f : 0, 0.36f, 0.02f, i ? 1 : 0.21f, 0.42f, 0.1f, 26);
                    }
                } else if (t == FRIDGE) { // tall white fridge
                    part(0.04f, 0, 0, 0.96f, 1.72f, 0.82f, 23);
                    part(0.04f, 1.1f, 0.82f, 0.96f, 1.125f, 0.825f, 3);
                    part(0.12f, 1.2f, 0.82f, 0.19f, 1.6f, 0.89f, 3);
                    part(0.12f, 0.56f, 0.82f, 0.19f, 1.02f, 0.89f, 3);
                    part(0.1f, 0.04f, 0.82f, 0.9f, 0.1f, 0.825f, 3);
                    part(0.56f, 1.38f, 0.82f, 0.68f, 1.52f, 0.84f, 5);  // magnets and a photo
                    part(0.74f, 1.3f, 0.82f, 0.84f, 1.4f, 0.84f, 25);
                    part(0.5f, 0.66f, 0.82f, 0.82f, 0.98f, 0.83f, 24);
                    part(0.54f, 0.72f, 0.83f, 0.78f, 0.94f, 0.835f, 22);
                    part(0.54f, 0.72f, 0.835f, 0.78f, 0.79f, 0.84f, 0);
                    part(0.3f, 1.72f, 0.24f, 0.58f, 1.92f, 0.52f, 24);  // plant on top
                    part(0.24f, 1.92f, 0.18f, 0.64f, 2.1f, 0.58f, 0);
                } else if (t == STOVE) { // oven with a frying pan on top
                    part(0, 0, 0, 1, 0.94f, 0.9f, 23);
                    part(0, 0.94f, 0, 1, 1, 0.93f, 23);
                    part(0.14f, 0.14f, 0.9f, 0.86f, 0.58f, 0.91f, 3);
                    part(0.18f, 0.18f, 0.91f, 0.82f, 0.52f, 0.92f, 20);
                    glint(0.25f, 0.38f, 0.921f);
                    part(0.2f, 0.62f, 0.9f, 0.8f, 0.66f, 0.96f, 3);
                    for (int i = 0; i < 4; i++) part(0.14f + i * 0.21f, 0.76f, 0.9f, 0.23f + i * 0.21f, 0.85f, 0.94f, 3);
                    part(0.56f, 1, 0.5f, 0.9f, 1.015f, 0.84f, 20);
                    part(0.56f, 1, 0.1f, 0.9f, 1.015f, 0.44f, 20);
                    part(0.08f, 1, 0.22f, 0.58f, 1.05f, 0.72f, 23);  // pan
                    part(0.08f, 1.05f, 0.22f, 0.58f, 1.16f, 0.26f, 23);
                    part(0.08f, 1.05f, 0.68f, 0.58f, 1.16f, 0.72f, 23);
                    part(0.08f, 1.05f, 0.26f, 0.12f, 1.16f, 0.68f, 23);
                    part(0.54f, 1.05f, 0.26f, 0.58f, 1.16f, 0.68f, 23);
                    part(0.58f, 1.1f, 0.44f, 0.9f, 1.15f, 0.5f, 3);
                    part(0.2f, 1.06f, 0.32f, 0.46f, 1.072f, 0.62f, 15); // fried egg
                    part(0.28f, 1.072f, 0.42f, 0.38f, 1.09f, 0.52f, 25);
                    part(0.3f, 0.4f, 0.96f, 0.56f, 0.66f, 0.98f, 24);   // tea towel
                    part(0.3f, 0.46f, 0.98f, 0.56f, 0.5f, 0.982f, 23);
                } else if (t == SINK) { // white cabinet, wooden countertop
                    part(0, 0, 0, 1, 0.86f, 0.88f, 23);
                    part(0.06f, 0.08f, 0.88f, 0.49f, 0.62f, 0.9f, 23);
                    part(0.51f, 0.08f, 0.88f, 0.94f, 0.62f, 0.9f, 23);
                    part(0.4f, 0.42f, 0.9f, 0.45f, 0.54f, 0.93f, 3);
                    part(0.55f, 0.42f, 0.9f, 0.6f, 0.54f, 0.93f, 3);
                    part(0, 0.68f, 0.88f, 1, 0.86f, 0.93f, 25);       // apron
                    part(0, 0.86f, 0, 1, 1, 0.96f, 25);
                    part(0.16f, 1, 0.3f, 0.84f, 1.008f, 0.84f, 3);
                    part(0.2f, 1.008f, 0.34f, 0.8f, 1.014f, 0.8f, 13);
                    part(0.45f, 1, 0.08f, 0.55f, 1.24f, 0.16f, 23);
                    part(0.46f, 1.18f, 0.16f, 0.54f, 1.24f, 0.4f, 23);
                    part(0.24f, 1, 0.1f, 0.34f, 1.1f, 0.18f, 23);
                    part(0.66f, 1, 0.1f, 0.76f, 1.1f, 0.18f, 23);
                    part(0.04f, 1, 0.3f, 0.13f, 1.2f, 0.39f, 24);       // soap bottle
                    part(0.86f, 1, 0.34f, 0.89f, 1.3f, 0.6f, 22);       // plates drying
                    part(0.92f, 1, 0.34f, 0.95f, 1.28f, 0.6f, 24);
                } else if (t == MICROWAVE) {
                    part(0.02f, 0, 0.18f, 0.98f, 0.62f, 0.74f, 23);
                    part(0.08f, 0.07f, 0.74f, 0.7f, 0.55f, 0.75f, 3);
                    part(0.13f, 0.12f, 0.75f, 0.65f, 0.5f, 0.76f, 20);
                    glint(0.2f, 0.36f, 0.761f);
                    for (int i = 0; i < 3; i++) part(0.79f, 0.1f + i * 0.13f, 0.74f, 0.9f, 0.18f + i * 0.13f, 0.77f, 3);
                    part(0.78f, 0.49f, 0.74f, 0.91f, 0.55f, 0.75f, 20);
                    part(0.14f, 0.62f, 0.3f, 0.34f, 0.76f, 0.5f, 24);   // potted herb on top
                    part(0.1f, 0.76f, 0.26f, 0.38f, 0.92f, 0.54f, 0);
                    part(0.5f, 0.62f, 0.32f, 0.82f, 0.67f, 0.62f, 22);  // cookbooks
                    part(0.53f, 0.67f, 0.34f, 0.8f, 0.72f, 0.6f, 5);
                }

            }
            continue;
        }
        if (t == BLOOM && off[x][y][z] == 5) { // lavender: grass blades with three purple spikes
            if (n + 36 > max) continue;
            const u8 lit = glow(x, y, z);
            const int uv[6][2] = {{0, 0}, {1, 0}, {1, 1}, {0, 0}, {1, 1}, {0, 1}};
            auto cross = [&](float cx, float cz, float half, float y0, float y1, int tile, int r, int g, int b, float amp) {
                for (int side = 0; side < 2; side++)
                    for (int q = 0; q < 6; q++) {
                        const float a = (uv[q][0] * 2 - 1) * half;
                        float tu = (tile % 4 * 16 + 0.01f + uv[q][0] * 15.98f) / 64;
                        float tv = 1 - (tile / 4 * 16 + 0.01f + (1 - uv[q][1]) * 15.98f) / 512;
                        v[n++] = {cx + a, y + (uv[q][1] ? y1 : y0), cz + (side ? -a : a), tu, tv, (u8)r, (u8)g, (u8)b, lit};
                        if (!from && uv[q][1]) addSway(n - 1, v[n - 1], amp);
                    }
            };
            cross(x + 0.5f, z + 0.5f, 0.4f, 0, 0.55f, 55, 255, 255, 255, 0.08f);
            const bool dark = rnd(x, z, 555) < 0.3f;
            for (int i = 0; i < 2; i++) {
                const float cx = x + 0.3f + i * 0.4f, cz = z + 0.25f + rnd(x * 3 + i, z, 556) * 0.5f;
                const float top = 0.7f + rnd(x, z * 3 + i, 557) * 0.3f;
                cross(cx, cz, 0.09f, top - 0.4f, top, 63, dark ? 92 : 186, dark ? 60 : 130, dark ? 210 : 255, 0.08f);
            }
            continue;
        }
        if ((t >= ROSE && t <= TORCH) || isCrop(t) || t == SEAGRASS || t == BLOOM) { // flowers, crops and seagrass: two crossed flat pictures
            if (n + 12 > max) continue;
            int stage = off[x][y][z] >= RIPE ? 3 : off[x][y][z] * 3 / RIPE;
            int tile = t == BLOOM ? 53 : t == SEAGRASS ? 48 : !isCrop(t) ? t + 1 : t == CROP ? 27 + stage : 32 + (t - CARROT) * 4 + stage;
            u8 lit = t == TORCH ? 255 : glow(x, y, z);
            const int uv[6][2] = {{0, 0}, {1, 0}, {1, 1}, {0, 0}, {1, 1}, {0, 1}};
            for (int side = 0; side < 2; side++)
                for (int q = 0; q < 6; q++) {
                    float a = 0.15f + uv[q][0] * 0.7f;
                    float tu = (tile % 4 * 16 + 0.01f + uv[q][0] * 15.98f) / 64;
                    float tv = 1 - (tile / 4 * 16 + 0.01f + (1 - uv[q][1]) * 15.98f) / 512;
                    v[n++] = {x + a, (float)(y + uv[q][1]), z + (side ? 1 - a : a), tu, tv, 255, 255, 255, lit};
                    if (!from && t != TORCH && uv[q][1]) addSway(n - 1, v[n - 1], isCrop(t) ? 0.07f : 0.11f);
                }
            continue;
        }
        // tall grass tufts: only decoration, so you can walk and build through them
        if (!from && t == GRASS && y + 1 < H && !map[x][y + 1][z] && rnd(x, z, 4321) < 0.22f && n + 12 <= max) {
            u8 lit = glow(x, y + 1, z);
            const int uv[6][2] = {{0, 0}, {1, 0}, {1, 1}, {0, 0}, {1, 1}, {0, 1}};
            for (int side = 0; side < 2; side++)
                for (int q = 0; q < 6; q++) {
                    float a = 0.08f + uv[q][0] * 0.84f;
                    float tu = (55 % 4 * 16 + 0.01f + uv[q][0] * 15.98f) / 64;
                    float tv = 1 - (55 / 4 * 16 + 0.01f + (1 - uv[q][1]) * 15.98f) / 512;
                    const bool fall = off[x][y][z] == 1;
                    v[n++] = {x + a, y + 1 + uv[q][1] * 0.65f, z + (side ? 1 - a : a), tu, tv, 255, (u8)(fall ? 150 : 255), (u8)(fall ? 90 : 255), lit};
                    if (uv[q][1]) addSway(n - 1, v[n - 1], 0.14f);
                }
        }
        for (int f = 0; f < 6; f++) {
            int axis = f / 2, dir = f & 1, c[3] = {x, y, z};
            c[axis] += dir ? 1 : -1;
            int nb = get(c[0], c[1], c[2]);
            if (isCube(nb) && ((nb != GLASS && !isStained(nb)) || t == nb || t == WATER)) continue;
            if (t == WATER && isWet(nb)) continue;
            u8 lit = glow(c[0], c[1], c[2]);
            int shade = axis == 1 ? (dir ? 100 : 55) : axis == 0 ? 80 : 68;
            int a1 = (axis + 1) % 3, a2 = (axis + 2) % 3;
            if (n + 6 > max) continue;
            int tile = isStained(t) ? 9 : t == AMETHYST ? 60 : t == TNT ? (off[x][y][z] ? 63 : axis == 1 ? 81 : 80) : isCute(t) ? CUTE_TILE + t - NEWBLOCK - 16 : isNewBlock(t) ? mcTile(blockInfo(t).tile, axis == 1 && dir) : t == PLANKP ? 49 : t == LOGP ? (axis == 1 ? 51 : 50) : t == LEAFP ? 52 : t == FARMLAND ? (axis == 1 && dir ? 31 : 2) : t == GRASS ? (axis != 1 ? 1 : dir ? 0 : 2) : t == WOOD && axis == 1 ? 6 : t == PLANK ? 7 : t == SAND ? 8 : t == GLASS ? 9 : t == WATER ? 13 : t >= BIRCH ? 16 + t - BIRCH : t;
            u8 light = t == GRASS ? 255 : shade * 255 / 100; // grass keeps its true colors
            // in a cave: natural stone somewhere above the open side of this face
            bool cave = false;
            if (shaderNow() && !inNether && !from && c[0] >= 0 && c[0] < W && c[2] >= 0 && c[2] < D)
                for (int k = c[1] + 1; k < H && !cave; k++) cave = get(c[0], k, c[2]) == STONE && !off[c[0]][k][c[2]];
            if (cave) { // glow vines light up what is around them
                for (int k = 0; k < 3 && lit < 110; k++)
                    if (get(c[0], c[1] + k, c[2]) == VINES && c[1] + k < H && off[c[0]][c[1] + k][c[2]] == 1) lit = 110;
            }
            // shader shadows: is a block between this face and the sun? (not for the thing in your hand)
            if (shaderOn && shaderQuality > 0 && (shaderPick || skyLook != 4) && !inNether && !from && t != WATER && !cave) // the new sky looks have shadows too
                for (int k = 1; c[1] + k < H && c[0] + k / 2 < W; k++) { // the sun leans toward +x
                    int above = get(c[0] + k / 2, c[1] + k, c[2]);
                    if (isCube(above) && above != GLASS) {
                        light = light * (60 + lit * 40 / 255) / 100; // lamps soften the shadow
                        break;
                    }
                }
            u8 rgbLight[3] = {light, light, light};
            if (isStained(t) || t == AMETHYST) {
                const int purple[3] = {180, 110, 235};
                const int *tint = t == AMETHYST ? purple : glassTint[glassSlot(t)];
                for (int k = 0; k < 3; k++) rgbLight[k] = light * tint[k] / 255;
            }
            if (isNewBlock(t) && blockInfo(t).tint && !isCute(t))
                for (int k = 0; k < 3; k++) rgbLight[k] = light * blockInfo(t).rgb[k] / 255;
            const int mark = off[x][y][z];
            if (t == LEAF && mark >= 2 && mark <= 4) { // autumn leaves
                const int fall[3][3] = {{200, 58, 40}, {238, 124, 30}, {244, 190, 48}};
                tile = 63;
                for (int k = 0; k < 3; k++) rgbLight[k] = light * fall[mark - 2][k] / 255;
            } else if (t == LEAF && mark == 5) { // lavender tree
                tile = 63;
                const int purple[3] = {158, 104, 228};
                for (int k = 0; k < 3; k++) rgbLight[k] = light * purple[k] / 255;
            } else if (t == GRASS && mark == 1) { // autumn ground
                const int top[3] = {214, 122, 44};
                tile = axis == 1 && dir ? 63 : 2;
                if (tile == 63)
                    for (int k = 0; k < 3; k++) rgbLight[k] = light * top[k] / 255;
            }
            // under water: turquoise in the shallows, dark blue where it is deep and wide
            if (t != WATER && isWet(nb)) {
                int top = c[1], wide = 0;
                while (top + 1 < H && isWet(get(c[0], top + 1, c[2]))) top++;
                for (int ox = -2; ox <= 2; ox++)
                    for (int oz = -2; oz <= 2; oz++) wide += isWet(get(c[0] + ox, top, c[2] + oz));
                float deep = (top - c[1]) * 0.25f + (wide - 9) / 22.0f;
                deep = deep < 0 ? 0 : deep > 1 ? 1 : deep;
                if (t >= NEWBLOCK + 32 && t < CORAL) deep *= 0.25f; // corals keep their colors
                for (int up = top + 2; up < H; up++)
                    if (get(c[0], up, c[2]) == STONE) { deep *= 0.2f; break; } // cave pools stay bright blue
                const float shallow[3] = {0.62f, 1.0f, 0.96f}, dark[3] = {0.16f, 0.36f, 0.66f};
                for (int k = 0; k < 3; k++) rgbLight[k] = (u8)(rgbLight[k] * (shallow[k] + (dark[k] - shallow[k]) * deep));
            }
            const int uv[6][2] = {{0, 0}, {1, 0}, {1, 1}, {0, 0}, {1, 1}, {0, 1}};
            for (int q = 0; q < 6; q++) {
                float p[3] = {(float)x, (float)y, (float)z};
                p[axis] += dir;
                p[a1] += uv[q][0];
                p[a2] += uv[q][1];
                int across = uv[q][axis == 0 ? 1 : 0], up = uv[q][axis == 0 ? 0 : 1];
                float tu = (tile % 4 * 16 + 0.01f + across * 15.98f) / 64;
                float tv = 1 - (tile / 4 * 16 + 0.01f + (1 - up) * 15.98f) / 512;
                u8 tone[3] = {rgbLight[0], rgbLight[1], rgbLight[2]};
                if (cave) { // soft shader light: dark corners, warm up high, cool green down low
                    int e1[3] = {c[0], c[1], c[2]}, e2[3] = {c[0], c[1], c[2]};
                    e1[a1] += uv[q][0] ? 1 : -1;
                    e2[a2] += uv[q][1] ? 1 : -1;
                    int corner[3] = {e1[0], e1[1], e1[2]};
                    corner[a2] = e2[a2];
                    bool s1 = isCube(get(e1[0], e1[1], e1[2])), s2 = isCube(get(e2[0], e2[1], e2[2]));
                    int ao = s1 && s2 ? 3 : s1 + s2 + isCube(get(corner[0], corner[1], corner[2]));
                    float high = (p[1] - 4) / 9.0f;
                    high = high < 0 ? 0 : high > 1 ? 1 : high;
                    const float low[3] = {0.72f, 0.90f, 0.84f}, top[3] = {1.0f, 0.93f, 0.74f};
                    for (int k = 0; k < 3; k++) tone[k] = (u8)(tone[k] * (1 - 0.15f * ao) * (low[k] + (top[k] - low[k]) * high));
                }
                v[n++] = {p[0], p[1], p[2], tu, tv, tone[0], tone[1], tone[2], lit};
                if (!from && (t == LEAF || t == LEAFP)) addSway(n - 1, v[n - 1], 0.045f);
            }
            if (!from && t == STONE && n + 36 <= max * 3 / 4) {
                const int cell[3] = {x, y, z};
                if (int ore = inCave(c[0], c[1], c[2]) ? oreAt(x, y, z) : NOORE) oreSpots(v, n, ore, cell, axis, dir);
            }
            if (!from && (t == PLANK || t == STONE || t == NEWBLOCK + 5) && off[x][y][z] && n + (cocoOn() ? 1536 : 36) <= max) { // crafting table, furnace and enchanting table
                const int cell[3] = {x, y, z};
                if (int kind = stationAt(x, y, z)) stationFace(v, n, kind, cell, axis, dir);
            }
            // bushy leaves: a jagged spray on every open side, poking out past the block
            // (skipped once the mesh is three quarters full, so the ground never goes missing)
            if (!from && (t == LEAF || t == LEAFP) && !(t == LEAF && off[x][y][z] >= 2) && n + 18 <= max * 3 / 4) {
                const float turn = rnd(x * 7 + f, z * 11 + y, 71) * 6.2832f;
                float tip[6][3], tipU[6], tipV[6], mid[3] = {x + 0.5f, y + 0.5f, z + 0.5f};
                mid[axis] += dir ? 0.56f : -0.56f;
                for (int k = 0; k < 6; k++) { // long and short points in turn
                    const float a = turn + k * 1.0472f, r = k % 2 ? 0.46f : 0.82f;
                    const float out = (k % 2 ? 0.1f : -0.14f) * (dir ? 1 : -1); // long tips bend back toward the block
                    for (int i = 0; i < 3; i++) tip[k][i] = mid[i];
                    tip[k][a1] += cosf(a) * r;
                    tip[k][a2] += sinf(a) * r;
                    tip[k][axis] += out;
                    tipU[k] = 0.5f + cosf(a) * r * 0.6f;
                    tipV[k] = 0.5f + sinf(a) * r * 0.6f;
                }
                auto leafAt = [&](const float *p, float u, float w, int bright) {
                    v[n++] = {p[0], p[1], p[2], (tile % 4 * 16 + 0.01f + u * 15.98f) / 64, 1 - (tile / 4 * 16 + 0.01f + w * 15.98f) / 512,
                              (u8)(rgbLight[0] * bright / 100), (u8)(rgbLight[1] * bright / 100), (u8)(rgbLight[2] * bright / 100), lit};
                    addSway(n - 1, v[n - 1], 0.06f);
                };
                for (int k = 0; k < 6; k++) {
                    const int next = (k + 1) % 6;
                    leafAt(mid, 0.5f, 0.5f, 84); // darker in the middle gives it depth
                    leafAt(tip[k], tipU[k], tipV[k], 100);
                    leafAt(tip[next], tipU[next], tipV[next], 100);
                }
            }
        }
    }
    }
    return n;
}
const int HELDV = 6000;
// the lantern in your hand: dark iron frame, glowing panes, stepped cap and a handle
static int lanternHeld(Vtx *v) {
    int n = 0;
    const float tu = (23 % 4 * 16 + 8) / 64.0f, tv = 1 - (23 / 4 * 16 + 8) / 512.0f; // the white tile
    // lamp: how much of its own warm light it keeps in the dark, 255 = fully glowing
    auto box = [&](float x0, float y0, float z0, float x1, float y1, float z1, int r, int g, int b, int lamp) {
        const float lo[3] = {x0, y0, z0}, hi[3] = {x1, y1, z1};
        const int uv[6][2] = {{0, 0}, {1, 0}, {1, 1}, {0, 0}, {1, 1}, {0, 1}};
        for (int f = 0; f < 6; f++) {
            int axis = f / 2, a1 = (axis + 1) % 3, a2 = (axis + 2) % 3;
            int shade = lamp == 255 ? 255 : axis == 1 ? (f & 1 ? 255 : 150) : axis == 0 ? 200 : 170;
            for (int q = 0; q < 6; q++) {
                float pt[3];
                pt[axis] = (f & 1) ? hi[axis] : lo[axis];
                pt[a1] = uv[q][0] ? hi[a1] : lo[a1];
                pt[a2] = uv[q][1] ? hi[a2] : lo[a2];
                v[n++] = {pt[0], pt[1], pt[2], tu, tv, (u8)(r * shade / 255), (u8)(g * shade / 255), (u8)(b * shade / 255), (u8)lamp};
            }
        }
    };
    auto iron = [&](float x0, float y0, float z0, float x1, float y1, float z1) { box(x0, y0, z0, x1, y1, z1, 70, 74, 104, 150); };
    iron(-0.30f, -0.50f, -0.30f, 0.30f, -0.40f, 0.30f);                  // base
    box(-0.24f, -0.40f, -0.24f, 0.24f, 0.08f, 0.24f, 255, 140, 30, 255); // orange glass
    for (int side = 0; side < 4; side++) {
        // a flat plate on one side of the glass, "out" from the middle
        auto plate = [&](float half, float y0, float y1, float out, int r, int g, int b) {
            float d = (side & 1) ? -out : out, near = (side & 1) ? -0.23f : 0.23f;
            float a = d < near ? d : near, c = d < near ? near : d;
            if (side < 2) box(-half, y0, a, half, y1, c, r, g, b, 255);
            else box(a, y0, -half, c, y1, half, r, g, b, 255);
        };
        plate(0.17f, -0.34f, 0.02f, 0.250f, 255, 200, 70);  // yellow
        plate(0.09f, -0.27f, -0.05f, 0.258f, 255, 248, 200); // bright flame in the middle
    }
    for (int i = 0; i < 4; i++) {
        float x = i % 2 ? 0.20f : -0.28f, z = i / 2 ? 0.20f : -0.28f;
        iron(x, -0.40f, z, x + 0.08f, 0.08f, z + 0.08f);                 // corner posts
    }
    iron(-0.025f, -0.40f, 0.24f, 0.025f, 0.08f, 0.275f);                 // bars across the panes
    iron(-0.025f, -0.40f, -0.275f, 0.025f, 0.08f, -0.24f);
    iron(0.24f, -0.40f, -0.025f, 0.275f, 0.08f, 0.025f);
    iron(-0.275f, -0.40f, -0.025f, -0.24f, 0.08f, 0.025f);
    iron(-0.31f, 0.08f, -0.31f, 0.31f, 0.17f, 0.31f);                    // cap, two steps
    iron(-0.20f, 0.17f, -0.20f, 0.20f, 0.27f, 0.20f);
    iron(-0.12f, 0.27f, -0.03f, -0.07f, 0.42f, 0.03f);                   // handle
    iron(0.07f, 0.27f, -0.03f, 0.12f, 0.42f, 0.03f);
    iron(-0.12f, 0.42f, -0.03f, 0.12f, 0.47f, 0.03f);
    return n;
}
// builds the 3D model of one thing, centered on 0,0,0, by putting it in an empty spot for a moment
static int heldMesh(Vtx *v, int t) {
    const int x = 2, y = H - 4, z = 2;
    Block oldMap[3][4][3];
    unsigned char oldOff[3][4][3];
    for (int i = 0; i < 3; i++)
        for (int j = 0; j < 4; j++)
            for (int k = 0; k < 3; k++) {
                oldMap[i][j][k] = map[x - 1 + i][y - 1 + j][z - 1 + k];
                oldOff[i][j][k] = off[x - 1 + i][y - 1 + j][z - 1 + k];
                map[x - 1 + i][y - 1 + j][z - 1 + k] = AIR;
                off[x - 1 + i][y - 1 + j][z - 1 + k] = 0;
            }
    int tall = isDoor(t) ? 2 : 1, solid = 0;
    for (int j = 0; j < tall; j++) map[x][y + j][z] = t;
    const int from[3] = {x, y, z}, to[3] = {x + 1, y + tall, z + 1};
    int n = mesh(v, solid, from, to, HELDV);
    for (int i = 0; i < 3; i++)
        for (int j = 0; j < 4; j++)
            for (int k = 0; k < 3; k++) {
                map[x - 1 + i][y - 1 + j][z - 1 + k] = oldMap[i][j][k];
                off[x - 1 + i][y - 1 + j][z - 1 + k] = oldOff[i][j][k];
            }
    for (int i = 0; i < n; i++) {
        v[i].x = (v[i].x - x - 0.5f) / tall;
        v[i].y = (v[i].y - y - 0.5f * tall) / tall; // doors are shrunk to fit
        v[i].z = (v[i].z - z - 0.5f) / tall;
        if (v[i].a < 130) v[i].a = 130;              // still easy to see at night
    }
    return n;
}
}

#include "mobs.h"
#include "playerview.h"
#include "items.h"
#include "ores.h"
#include "mcitems.h"
#include "chest.h"
#include "pets.h"
#include "drops.h"
#include "sweetcat.h"
#include "boat.h"
#include "dog.h"
#include "stations.h"
#include "potions.h"
#include "lan.h"
#include "rails.h"
#include "deco.h"
namespace bw {
const int SHADOWV = 36000;
// a round shadow like in Minecraft, for mobs. cheap, and it never goes blotchy
static void roundShadow(Vtx *out, int &n, float x, float y, float z, float size) {
    const int STEPS = 12;
    if (n + STEPS * 3 > SHADOWV) return;
    const int px = (int)floorf(x), pz = (int)floorf(z);
    int gy = (int)floorf(y - 0.05f);
    for (int down = 0; down < 6 && !isCube(get(px, gy, pz)); down++) gy--;
    if (!isCube(get(px, gy, pz))) return; // too high above the ground
    const float top = gy + 1.02f, u = (13 % 4 * 16 + 8) / 64.0f, w = 1 - (13 / 4 * 16 + 8) / 512.0f; // the water tile is see-through
    const float high = y - top > 0 ? y - top : 0, r = size / (1 + high * 0.35f); // smaller while in the air
    for (int i = 0; i < STEPS; i++) {
        const float a = i * 6.2832f / STEPS, b = (i + 1) * 6.2832f / STEPS;
        out[n++] = {x, top, z, u, w, 0, 0, 0, 0};
        out[n++] = {x + sinf(a) * r, top, z + cosf(a) * r, u, w, 0, 0, 0, 0};
        out[n++] = {x + sinf(b) * r, top, z + cosf(b) * r, u, w, 0, 0, 0, 0};
    }
}
// shadows shaped like the body: each model is pressed flat onto the ground, slanting away from the sun
static void castShadow(Vtx *out, int &n, const Vtx *body, int count, float x, float y, float z) {
    if (count <= 0 || n + count > SHADOWV) return;
    const int px = (int)floorf(x), pz = (int)floorf(z);
    int gy = (int)floorf(y - 0.05f);
    for (int down = 0; down < 6 && !isCube(get(px, gy, pz)); down++) gy--;
    if (!isCube(get(px, gy, pz))) return; // too high above the ground
    const float top = gy + 1.03f, u = (13 % 4 * 16 + 8) / 64.0f, w = 1 - (13 / 4 * 16 + 8) / 512.0f; // the water tile is see-through
    for (int i = 0; i < count; i++) {
        const float h = body[i].y > top ? body[i].y - top : 0;
        out[n++] = {body[i].x + h * 0.45f, top, body[i].z + h * 0.25f, u, w, 0, 0, 0, 0};
    }
}
}
#include "punchcat.h"
#include "guns.h"
#include "katana.h"
#include "shadow.h"
#include "smiley.h"
#include "mobnews.h"
static int totemCount(int add = 0) {
    static int n = -1;
    const char *path = "sdmc:/3ds/BlockWorld3D/totem.bin";
    if (n < 0) {
        n = 0;
        if (FILE *f = fopen(path, "rb")) {
            if (fread(&n, sizeof(n), 1, f) != 1 || n < 0 || n > 9) n = 0;
            fclose(f);
        }
    }
    if (add) {
        n += add;
        if (FILE *f = fopen(path, "wb")) fwrite(&n, sizeof(n), 1, f), fclose(f);
    }
    return n;
}
#include "icons.h"
#include "invmenu.h"
#include "pause.h"
#include "chatlog.h"
#include "rain.h"
#include "fireworks.h"
#include "village.h"
#include "nether.h"
#include "end.h"
#include "xp.h"
#include "treasure.h"
#include "campfire.h"
#include "tvshow.h"
#include "mining.h"
// totems are kept on the SD card. add changes the count, the result is how many you have
static void runWorld(unsigned seed, int mode, int diff, C3D_RenderTarget *top, C3D_RenderTarget *bottom) {
    using namespace bw;
    const char *names[TYPES] = {"", "Grass", "Dirt", "Stone", "Wood", "Leaves", "Planks", "Sand", "Glass", "Rose", "Daisy", "Torch", "Water", "Bed", "Table", "Chair", "Rug",
        "Lantern", "Dresser", "Stool", "Bookshelf", "Pot", "Painting", "Candle", "Vines", "Birch", "Oak", "Redwood",
        "Sofa", "Armchair", "Rocker", "TV", "Lowtable", "Curtain", "Fridge", "Stove", "Sink", "Microwave", "Farmland", "Wheat", "Carrot", "Potato", "Tomato", "Cabbage", "Seagrass", "Door", "Chest", "Pink wood", "Pink log", "Blossoms", "Fence", "Bloom", "Pink door"};
    int rgb[TYPES][3] = {{0, 0, 0}, {105, 180, 60}, {135, 95, 60}, {130, 130, 135}, {110, 80, 45}, {240, 155, 190}, {170, 132, 80}, {218, 204, 150}, {200, 230, 240}, {220, 40, 50}, {245, 205, 40}, {255, 190, 60}, {50, 110, 220}, {190, 50, 60}, {170, 132, 80}, {170, 132, 80}, {190, 50, 60},
        {255, 200, 90}, {170, 132, 80}, {230, 140, 160}, {110, 80, 45}, {236, 150, 188}, {60, 130, 230}, {255, 230, 170}, {70, 130, 50}, {212, 192, 156}, {188, 126, 68}, {154, 90, 68},
        {182, 160, 214}, {62, 160, 182}, {146, 102, 64}, {60, 60, 66}, {232, 235, 238}, {222, 132, 148}, {232, 235, 238}, {232, 235, 238}, {232, 235, 238}, {232, 235, 238}, {108, 74, 48}, {204, 164, 52}, {225, 115, 25}, {185, 145, 85}, {210, 40, 30}, {130, 190, 90}, {60, 150, 90}, {170, 132, 80}, {150, 100, 60}, {232, 160, 180}, {92, 52, 68}, {240, 150, 188}, {232, 160, 180}, {245, 170, 200}, {232, 160, 180}};
    for (int i = 0; i < 37; i++) {
        names[NEWBLOCK + i] = newBlocks[i].name;
        memcpy(rgb[NEWBLOCK + i], newBlocks[i].rgb, sizeof(rgb[0]));
    }
    names[GAP] = names[PORTALID] = "";
    for (int i = 0; i < TYPES - MORE; i++) {
        names[MORE + i] = newBlocks[37 + i].name;
        memcpy(rgb[MORE + i], newBlocks[37 + i].rgb, sizeof(rgb[0]));
    }
    const char *coralNames[5] = {"Blue coral", "Pink coral", "Purple coral", "Red coral", "Yellow coral"};
    for (int i = 0; i < 5; i++) {
        names[CORAL + i] = coralNames[i];
        memcpy(rgb[CORAL + i], newBlocks[32 + i].rgb, sizeof(rgb[0]));
    }
    names[TNT] = "TNT";
    names[PINKGLASS] = "Pink glass";
    names[AMETHYST] = "Amethyst";
    const char *glassNames[7] = {"Pink glass", "Blue glass", "Purple glass", "Green glass", "Yellow glass", "Red glass", "White glass"};
    for (int i = 0; i < 7; i++) {
        const int t = i ? BLUEGLASS + i - 1 : PINKGLASS;
        names[t] = glassNames[i];
        memcpy(rgb[t], glassTint[i], sizeof(rgb[0]));
    }
    rgb[PINKGLASS][0] = 255, rgb[PINKGLASS][1] = 160, rgb[PINKGLASS][2] = 205;
    rgb[AMETHYST][0] = 180, rgb[AMETHYST][1] = 110, rgb[AMETHYST][2] = 235;
    rgb[TNT][0] = 200, rgb[TNT][1] = 50, rgb[TNT][2] = 45;
    bool creative = mode == 1;
    int have[TYPES] = {0}, pick = GRASS;
    int hand = -1, handPick = GRASS; // tool or food in your hand (see items.h), -1 = holding the block
    auto loading = [&](const char *step) { // stays on screen while the next step runs
        const u32 white = C2D_Color32(255, 255, 255, 255), edge = C2D_Color32(30, 24, 34, 255),
                  face = C2D_Color32(202, 196, 204, 255), dark = C2D_Color32(50, 44, 58, 255),
                  pink = C2D_Color32(255, 160, 200, 255), gold = C2D_Color32(255, 232, 130, 255);
        const char *tips[3] = {"Ripe crops drop food. It flies to you!", "Bone meal makes crops grow faster.",
                               "On farmland, LEFT or RIGHT picks a seed."};
        const int done = step[0] >= '1' && step[0] <= '4' ? step[0] - '0' : 4; // safe mode text = last step
        const int view = seed % 700; // a different part of the panorama for each world
        auto box = [](float x, float y, float w, float h, u32 c) { C2D_DrawRectSolid(x, y, 0, w, h, c); };
        C3D_FrameBegin(C3D_FRAME_SYNCDRAW);
        C2D_TargetClear(top, dark);
        C2D_SceneBegin(top);
        scene(view, 0, true);
        pm::pixelText("BlockWorld3D", 202, 23, 4, edge); // shadow
        pm::pixelText("BlockWorld3D", 200, 20, 4, white);
        box(28, 70, 344, 140, edge);
        box(30, 72, 340, 136, face);
        pm::pixelText("Loading...", 200, 80, 1, dark);
        box(36, 96, 328, 106, dark);
        pm::pixelText(tips[seed % 3], 200, 112, 1, white);
        pm::pixelText(step, 200, 148, 1, gold);
        box(48, 172, 304, 14, edge);
        for (int i = 0; i < 4; i++) box(50 + i * 75, 174, 74, 10, i < done ? pink : C2D_Color32(96, 88, 108, 255));
        C2D_TargetClear(bottom, dark);
        C2D_SceneBegin(bottom);
        scene(view, 40, true); // lines up with the top screen
        C3D_FrameEnd(0);
    };
    const char *safeFile = "sdmc:/3ds/BlockWorld3D/safe6.txt";
    int unfinished = 0;
    safeLevel = 0; // everything on
    if (FILE *f = fopen(safeFile, "r")) {
        if (fscanf(f, "%d %d", &safeLevel, &unfinished) != 2) { safeLevel = 0; unfinished = 0; }
        fclose(f);
    }
    if (unfinished && safeLevel < 5) safeLevel++; // the last start never finished
    auto noteStart = [&](int waiting) {
        if (FILE *f = fopen(safeFile, "w")) {
            fprintf(f, "%d %d\n", safeLevel, waiting);
            fclose(f);
        }
    };
    noteStart(1);
    if (safeLevel >= 3) fancyWater = false;
    windOn = true; // plants always wave
    const char *safeText[6] = {"", "Safe 1: no clouds", "Safe 2: + no held block", "Safe 3: + no water effects",
                               "Safe 4: + no mobs or pets", "Safe 5: + no shader"};
    int frames = 0;
    loading("1/4 Building the land");
    inNether = inEnd = false;
    oreSeed = seed;
    generate(seed);
    float p[3] = {W / 2 + 0.5f, H - 1, tropical ? 4.5f : D / 2 + 0.5f}, yaw = 0, pitch = -0.2f, vy = 0;
    if (sakura) { p[2] = D / 2 + 7.5f; yaw = -1.85f; } // on the bank, facing down the river
    while (p[1] > 1 && !blocked(p[0], p[1] - 0.1f, p[2])) p[1] -= 0.1f;
    C2D_TextBuf tb = C2D_TextBufNew(256);
    osSetSpeedupEnable(true);
    irrstInit(); // New 3DS C-Stick
    HIDUSER_EnableGyroscope();
    float gyroRaw = 14.375f; // raw units per degree per second
    HIDUSER_GetGyroscopeRawToDpsCoefficient(&gyroRaw);
    u64 last = osGetTime();

    Vtx *vbo = (Vtx *)linearAlloc(MAXV * sizeof(Vtx));
    if (!vbo) { C2D_TextBufDelete(tb); return; }
    Vtx *mobVbo = (Vtx *)linearAlloc(MOBV * sizeof(Vtx));
    if (!mobVbo) { linearFree(vbo); C2D_TextBufDelete(tb); return; }
    Vtx *heldVbo = (Vtx *)linearAlloc(HELDV * sizeof(Vtx));
    int heldType = -1, heldVerts = 0;
    Vtx *playerVbo = (Vtx *)linearAlloc(PLAYERV * sizeof(Vtx));
    bool zlWas = false;
    float stride = 0, lastX = p[0], lastZ = p[2], stepDist = 1.4f; // the first step comes quickly
    clearMobs(); clearOrbs();
    float redFlash = 0;
    const char *cause = "You died"; // what hurt you last
    DVLB_s *dvlb = DVLB_ParseFile((u32 *)vshader_shbin, vshader_shbin_size);
    shaderProgram_s program;
    shaderProgramInit(&program);
    shaderProgramSetVsh(&program, &dvlb->DVLE[0]);
    int loc = shaderInstanceGetUniformLocation(program.vertexShader, "projection");
    int verts = 0, solid = 0;
    int skyLoc = shaderInstanceGetUniformLocation(program.vertexShader, "sky");
    int lampLoc = shaderInstanceGetUniformLocation(program.vertexShader, "lamp");
    C3D_Tex tex;
    C3D_TexInit(&tex, 64, 512, GPU_RGBA8);
    C3D_TexSetFilter(&tex, GPU_NEAREST, GPU_NEAREST);
    makeTexture(&tex, rgb);
    startIcons(&tex);
    static C3D_FogLut fogLut;
    const Shader *fx = shaderNow() && safeLevel < 5 ? &shaderPacks[shaderNow() - 1] : nullptr;
    if (fx) FogLut_Exp(&fogLut, fx->v[9] / 1000.0f, 1.5f, 0.1f, 80.0f);
    bool dirty = true;
    touchPosition prevTouch = {};
    bool dragging = false;
    bool scoping = false; // looking through the spyglass
    const float DAY = 600; // seconds in a full day and night
    float dayTime = DAY * 0.1f;
    char msg[48] = "Tap CHAT for commands";
    bw::chatClear();
    bw::smileyReset();
    int health = 20, hunger = 20, apples = 0, leaves = 0, baked = 0;
    bool sitting = false;
    Boat boat = {};
    loadDogs(seed, p[0], p[2]);
    float dogTimer = 0;
    int seat[3] = {0, 0, 0}, seatType = AIR;
    float seatYaw = 0;
    int hoe = 0, seeds = 0, wheat = 0, bread = 0, grassBroken = 0;
    int veg[4] = {0}, bakedPotato = 0, seedPick = 0;
    int fish = 0, cookedFish = 0;
    bool fishing = false;
    u64 biteAt = 0; // when the fish bites
    int weather = 0; // 0 sunny, 1 rain, 2 storm
    float weatherTime = 90, gloom = 0, flash = 0, boltTime = 6, thunderTime = 0;
    int *stock[5] = {&seeds, &veg[0], &veg[1], &veg[2], &veg[3]}; // same order as CROP to CABBAGE
    float growTime = 0, waterTime = 0, swing = 0; // swing: 1 just after L or R, 0 at rest
    bool mineArmed = false;                       // L is held and started on a block
    float mineTime = 0, mineNeed = 1, mineTick = 0;
    int mineCell[3] = {0, -1, 0}, mineN[3] = {0, 1, 0};
    int bar[TYPES], barN = 0; // survival hotbar: only blocks you own, in the order you got them
    auto syncBar = [&]() {
        int n = 0;
        for (int i = 0; i < barN; i++)
            if (have[bar[i]] > 0) bar[n++] = bar[i];
        barN = n;
        for (int t = GRASS; t < TYPES; t++) {
            if (have[t] <= 0) continue;
            bool listed = false;
            for (int i = 0; i < barN && !listed; i++) listed = bar[i] == t;
            if (!listed) bar[barN++] = t;
        }
        if (!creative && barN && have[pick] <= 0) pick = bar[0];
    };
    float hungerTime = 0, healTime = 0, peak = p[1];
    const float spawn[3] = {p[0], p[1], p[2]};
    int sticks = 0, pickaxe = 0;
    bool invOpen = false;
    loading("2/4 Reading your save");
    char path[64];
    snprintf(path, sizeof(path), "sdmc:/3ds/BlockWorld3D/w%u.dat", seed);
    loadVillage(seed);
    loadRails(seed);
    loadDeco(seed);
    static Block fresh[W][H][D]; // the land before your changes
    memcpy(fresh, map, sizeof(map));
    if (FILE *f = fopen(path, "rb")) { // load the saved world
        Save sv;
        static unsigned char loaded[1][1][D]; // one row at a time
        bool small = false, prev = false;
        auto grid = [&](auto to) { // an old save fills one corner of the new world
            const int sw = prev ? PREV : small ? 48 : W, sd = prev ? PREV : small ? 48 : D;
            for (int x = 0; x < sw; x++)
                for (int y = 0; y < H; y++) {
                    if (fread(loaded[0][0], sd, 1, f) != 1) return false;
                    for (int z = 0; z < sd; z++) to[x][y][z] = loaded[0][0][z];
                }
            return true;
        };
        bool head = fread(&sv, sizeof(sv), 1, f) == 1 && (sv.magic == MAGIC || sv.magic == PREVMAGIC || sv.magic == OLDMAGIC);
        small = head && sv.magic == OLDMAGIC;
        prev = head && sv.magic == PREVMAGIC;
        if (head && grid(map)) {
            p[0] = sv.x; p[1] = sv.y; p[2] = sv.z; yaw = sv.yaw; pitch = sv.pitch; dayTime = sv.time;
            health = sv.health; hunger = sv.hunger; apples = sv.apples; creative = sv.creative;
            sticks = sv.sticks; pickaxe = sv.pickaxe;
            for (int i = 0; i < 32; i++) have[i] = sv.have[i];
            int more[32] = {0}; // not in older saves
            if (fread(more, sizeof(more), 1, f) == 1) {
                for (int i = 32; i < TYPES && i < 64; i++) have[i] = more[i - 32];
                if (!grid(off) || fread(&baked, sizeof(baked), 1, f) != 1) {
                    memset(off, 0, sizeof(off));
                    baked = 0;
                }
                int farm[4];
                if (fread(farm, sizeof(farm), 1, f) == 1) { hoe = farm[0]; seeds = farm[1]; wheat = farm[2]; bread = farm[3]; }
                int extra[5];
                if (fread(extra, sizeof(extra), 1, f) == 1) {
                    int sea[2]; // not in older saves
                    if (fread(sea, sizeof(sea), 1, f) == 1) {
                        fish = sea[0]; cookedFish = sea[1];
                        int late[64]; // counts for blocks number 64 and up
                        if (fread(late, sizeof(late), 1, f) == 1) {
                            for (int i = 64; i < TYPES && i < 128; i++) have[i] = late[i - 64];
                            int newest[128]; // blocks number 128 and up. older saves have fewer or none
                            const int got = (int)fread(newest, sizeof(int), 128, f);
                            for (int i = 128; i < TYPES && i - 128 < got; i++) have[i] = newest[i - 128];
                            u32 high = 0;
                            if (got == 128 && fread(&high, sizeof(high), 1, f) == 1 && high == HIGHMAGIC && readBytes(f, map, 8)) {
                                int count = 0, value = 0;
                                if (fread(&count, sizeof(count), 1, f) == 1)
                                    for (int i = 256; i < 256 + count && fread(&value, sizeof(value), 1, f) == 1; i++)
                                        if (i < TYPES) have[i] = value;
                            }
                        }
                    }
                    for (int i = 0; i < 4; i++) veg[i] = extra[i];
                    bakedPotato = extra[4];
                }
            }
            peak = p[1];
            strcpy(msg, "World loaded");
        }
        fclose(f);
    }

    if (lanRole) lanStart();
    Vtx *lanVbo = lanRole ? (Vtx *)linearAlloc(PLAYERV * sizeof(Vtx)) : nullptr;

    char chestPath[64];
    snprintf(chestPath, sizeof(chestPath), "sdmc:/3ds/BlockWorld3D/w%u.chest", seed);
    loadChests(chestPath);
    loadHunt(seed);
    int gear[10] = {0}; // extra tools made (bits), one spare slot, then how many of each of the 8 treats
    float eating = 0;   // seconds R has been held on food
    struct Fused { int x, y, z; float t; }; // TNT that has been lit, and seconds left
    Fused fused[16];
    int fusedN = 0;
    bool gliding = false; // flying with the elytra
    float glide = 0, boost = 0; // glide speed, and seconds left of a rocket push
    float soak = 0;     // damage that got past your armor but is less than a whole point
    const float AIR_MAX = 15; // seconds you can hold your breath
    float air = AIR_MAX, drownWait = 0;
    char gearPath[64];
    snprintf(gearPath, sizeof(gearPath), "sdmc:/3ds/BlockWorld3D/w%u.gear", seed);
    if (FILE *f = fopen(gearPath, "rb")) {
        if (fread(gear, sizeof(int), 2, f) != 2) gear[0] = gear[1] = 0;
        if (fread(gear + 2, sizeof(int), 8, f) != 8) memset(gear + 2, 0, 8 * sizeof(int)); // not in older saves
        fclose(f);
    }
    toolsShown = gear[1];
    loadOres(seed);
    loadPotions(seed);
    mcFoodFile(seed, false);
    if (villageX < 0 && !tropical && !skyKind && findVillageSpot(fresh, p)) { // old and new worlds get one by themselves
        buildVillage(villageX, villageZ);
        saveVillage(seed);
    }
    growBeds();
    if (!skyKind) growReef(seed); // after the village, so it only fills water
    loadNether(seed);
    loadXp(seed);
    float portalTime = 0;
    bool portalUsed = true; // step out of a portal before it works again
    float endYaw = 0; // which way you looked before The End
    auto leaveNether = [&]() {
        if (inEnd) { leaveEnd(p); yaw = endYaw; clearMobs(); clearOrbs(); collectDrops(); dirty = true; return; }
        if (!inNether) return;
        swapDimension();
        clearMobs(); clearOrbs(); collectDrops();
        dirty = true;
    };
    auto chestKey = [&](const int *c) { // same numbers as old worlds, the Nether has its own
        int key = c[0] < 48 && c[2] < 48 ? c[0] + c[1] * 48 + c[2] * 48 * H
                : c[0] < PREV && c[2] < PREV ? 100000 + c[0] + c[1] * PREV + c[2] * PREV * H
                : 300000 + c[0] + c[1] * W + c[2] * W * H;
        return inNether ? key + 1000000 : key;
    };
    if (creative) { // once per world: empty the block inventory saved by older builds
        char mark[64];
        snprintf(mark, sizeof(mark), "sdmc:/3ds/BlockWorld3D/w%u.empty", seed);
        if (FILE *f = fopen(mark, "rb")) fclose(f);
        else {
            memset(have, 0, sizeof(have));
            if (FILE *m = fopen(mark, "wb")) fclose(m);
        }
    }
    loading("3/4 Loading pets and add-ons");
    loadPets(p);
    loadSweet(seed);
    int addonLoaded = 0;
    for (int i = 0; i < PET_TYPES; i++) addonLoaded += pets[i].count > 0;
    snprintf(msg, sizeof(msg), "Add-on mobs: %d, PatPat: %s", addonLoaded, patOn ? "ON" : "OFF");
    bool invTap = false; // a tap for the inventory menu
    int tapX = 0, tapY = 0;
    const char *itemNames[CHEST_ITEMS];
    int *bag[CHEST_ITEMS], items = 0;
    auto addItem = [&](const char *name, int *count) { itemNames[items] = name; bag[items++] = count; };
    for (int i = GRASS; i <= MICROWAVE; i++)
        if (i != WATER) addItem(names[i], &have[i]);
    addItem(names[DOOR], &have[DOOR]);
    addItem(names[CHEST], &have[CHEST]);
    addItem("Sticks", &sticks);
    addItem("Wheat", &wheat);
    addItem("Bread", &bread);
    addItem("Apples", &apples);
    addItem("Baked apples", &baked);
    addItem("Fish", &fish);
    addItem("Cooked fish", &cookedFish);
    addItem("Wheat seeds", &seeds);
    addItem("Carrots", &veg[0]);
    addItem("Potatoes", &veg[1]);
    addItem("Tomatoes", &veg[2]);
    addItem("Cabbages", &veg[3]);
    addItem("Baked potatoes", &bakedPotato);
    for (int i = PLANKP; i <= DOORP; i++) addItem(names[i], &have[i]);

    if (safeLevel) snprintf(msg, sizeof(msg), "%s", safeText[safeLevel]);
    loading(safeLevel ? safeText[safeLevel] : "4/4 Drawing the first frame");
    while (aptMainLoop()) {
        hidScanInput();
        u32 down = hidKeysDown(), held = hidKeysHeld();
        if (down & KEY_SELECT) {
            if (runPause(top, bottom)) break;
            fx = shaderNow() && safeLevel < 5 ? &shaderPacks[shaderNow() - 1] : nullptr; // Settings may have changed
            if (fx) FogLut_Exp(&fogLut, fx->v[9] / 1000.0f, 1.5f, 0.1f, 80.0f);
            dirty = true;
            last = osGetTime();
            dragging = fishing = false;
            dirty = true; // the sky look may have changed, so redo the shadows
            continue;
        }
        u64 now = osGetTime();
        float dt = (now - last) / 1000.0f;
        if (dt > 0.1f) dt = 0.1f;
        last = now;

        if (down & (KEY_L | KEY_R)) swing = 1;
        else swing = swing > dt * 4 ? swing - dt * 4 : 0;
        gunReady = gunOn() && hand < 0;
        katanaReady = katanaOn() && !gunReady && hand < 0;
        if ((down & KEY_L) && hand < 0 && !gunReady && !katanaReady && punchCatOn()) { // bare hands (no tool or food): cat time
            if (punchTime <= 0) punchStart = now;
            punchTime = 0.7f;               // the swing, then 0.4 s more like the pack
        } else punchTime = punchTime > dt ? punchTime - dt : 0;

        // look
        irrstScanInput();
        held |= irrstKeysHeld() & (KEY_CSTICK_LEFT | KEY_CSTICK_RIGHT | KEY_CSTICK_UP | KEY_CSTICK_DOWN);
        const float aimSpeed = scoping ? 0.25f : 1; // finer aiming through the spyglass
        if (held & KEY_CSTICK_LEFT) yaw -= 2 * dt * lookSpeed / 2 * aimSpeed;
        if (held & KEY_CSTICK_RIGHT) yaw += 2 * dt * lookSpeed / 2 * aimSpeed;
        if (held & KEY_CSTICK_UP) pitch += (invertY ? -1.5f : 1.5f) * dt * lookSpeed / 2 * aimSpeed;
        if (held & KEY_CSTICK_DOWN) pitch -= (invertY ? -1.5f : 1.5f) * dt * lookSpeed / 2 * aimSpeed;
        if (held & KEY_Y) yaw -= 2 * dt * lookSpeed / 2 * aimSpeed;
        if (held & KEY_X) pitch += 1.5f * dt * lookSpeed / 2 * aimSpeed;
        if (held & KEY_B) pitch -= 1.5f * dt * lookSpeed / 2 * aimSpeed;
        bool zl = irrstKeysHeld() & KEY_ZL; // New 3DS: change view
        if (zl && !zlWas) viewMode = (viewMode + 1) % 3;
        zlWas = zl;
        // touch: tap the hotbar, or drag above it to look around
        touchPosition tp = {};
        if (held & KEY_TOUCH) hidTouchRead(&tp);
        syncBar();
        if (down & KEY_TOUCH) {
            const int shownPage = creative ? menuPage(pick) : 0;
            int barEnd = shownPage == 1 || shownPage == 2 ? 62 : shownPage == 0 ? 66 : 44; // hotbar is at the top
            dragging = !invOpen && tp.py >= 110;
            bool onInv = invOpen ? tp.px >= 180 && tp.px < 242 && tp.py < 40 : tp.px >= 104 && tp.px < 152 && tp.py >= 70 && tp.py < 108;
            if (onInv) { invOpen = !invOpen; dragging = false; }
            else if (invOpen && (tp.py >= 40 || tp.px < 178)) { invTap = true; tapX = tp.px; tapY = tp.py; }
            if (!invOpen && !dragging && tp.py < barEnd && tp.px >= 4 && tp.px < 316)
                {
                int page = creative ? menuPage(pick) : 0, slot = (tp.py >= 33 ? 6 : 0) + (tp.px - 4) / 52;
                if (page == 5) { int t = NEWBLOCK + (pick - NEWBLOCK) / 6 * 6 + (tp.px - 4) / 52; if (t < TYPES && t != GAP && t != PORTALID) pick = t; }
                else if (page == 4) pick = PLANKP + ((tp.px - 4) / 52 > 5 ? 5 : (tp.px - 4) / 52);
                else if (page == 3) { const int five[5] = {BIRCH, OAK, REDWOOD, DOOR, CHEST}; int k = (tp.px - 4) / 63; pick = five[k > 4 ? 4 : k]; }
                else if (page == 1) pick = BED + slot;
                else if (page == 2) { if (SOFA + slot <= MICROWAVE) pick = SOFA + slot; }
                else {
                    int k = (tp.px - 7) / 34;
                    k = barStart + (k < 0 ? 0 : k > 8 ? 8 : k);
                    if (creative) pick = GRASS + k;
                    else if (k < barN) pick = bar[k];
                }
            }
        } else if ((held & KEY_TOUCH) && dragging) {
            yaw += ((int)tp.px - (int)prevTouch.px) * 0.006f * lookSpeed * aimSpeed;
            pitch -= ((int)tp.py - (int)prevTouch.py) * (invertY ? -0.006f : 0.006f) * lookSpeed;
        }
        if (!(held & KEY_TOUCH)) dragging = false;
        prevTouch = tp;
        if (gyroOn) { // tilt the console to aim. flip a sign here if a direction feels backwards
            angularRate g;
            hidGyroRead(&g);
            const float k = dt * 0.0174533f / gyroRaw; // raw -> radians this frame
            if (abs(g.z) > 40) yaw -= g.z * k; // small shakes are ignored
            if (abs(g.y) > 40) pitch += g.y * k * (invertY ? -1 : 1);
        }
        if (pitch > 1.4f) pitch = 1.4f;
        if (pitch < -1.4f) pitch = -1.4f;

        // move
        circlePosition cp;
        hidCircleRead(&cp);
        float side = abs(cp.dx) > 30 ? cp.dx / 156.0f : 0, fwd = abs(cp.dy) > 30 ? cp.dy / 156.0f : 0;
        // in the minecart: up and down on the pad, D-pad down gets off
        if (cart.riding) {
            float at[3], turn;
            cartPos(at);
            bool stay = !inNether && fabsf(p[0] - at[0]) < 1.5f && fabsf(p[2] - at[2]) < 1.5f;
            if (stay && (down & KEY_DDOWN)) stay = false, strcpy(msg, "You got out of the minecart"), p[1] += 0.3f;
            else if (stay) {
                stay = cartRide(fwd, yaw, dt, turn);
                if (!stay) strcpy(msg, "The activator rail tipped you out");
                yaw += turn;
                cartPos(p);
            }
            cart.riding = stay;
            if (!stay) saveRails(seed);
            sitting = false;
            vy = 0;
            peak = p[1];
            side = fwd = 0;
            down &= ~(KEY_DDOWN | KEY_DUP | KEY_A);
            held &= ~(KEY_DDOWN | KEY_DUP | KEY_A);
        } else if (!inNether && !boat.riding && (down & KEY_A) && cartNear(p)) {
            cart.riding = true;
            sitting = false;
            cartPos(p);
            down &= ~KEY_A;
            held &= ~KEY_A;
        }
        // on a strider: you walk as usual and it carries you. D-pad down gets off
        if (rideMob >= 0) {
            const Mob &m = mobs[rideMob];
            if (!m.alive || !rideable(m.type) || fabsf(p[0] - m.x) > 3 || fabsf(p[2] - m.z) > 3) rideMob = -1;
            else {
                if (down & KEY_DDOWN) rideMob = -1, strcpy(msg, "You got off");
                down &= ~KEY_DDOWN;
                held &= ~KEY_DDOWN;
                sitting = false;
            }
        } else if (!boat.riding && !cart.riding && (down & KEY_A)) {
            const float from[3] = {p[0], p[1] + 1.6f, p[2]};
            const float look[3] = {sinf(yaw) * cosf(pitch), sinf(pitch), cosf(yaw) * cosf(pitch)};
            Hit wall = trace(from, look, 4);
            const int a = aimedMob(from, look, wall.block && wall.dist < 4 ? wall.dist : 4);
            if (a >= 0 && rideable(mobs[a].type) && mobs[a].baby <= 0) {
                rideMob = a;
                mobs[a].kept = true;
                p[0] = mobs[a].x;
                p[1] = mobs[a].y;
                p[2] = mobs[a].z;
                down &= ~KEY_A;
                held &= ~KEY_A;
                strcpy(msg, "Riding! D-pad down to get off");
            }
        }
        // in the boat: the pad rows it, D-pad down gets off
        if (boat.riding && (inNether || fabsf(p[0] - boat.x) > 1 || fabsf(p[2] - boat.z) > 1)) boat.riding = false; // you were moved away
        if (boat.riding) {
            sitting = false;
            if (down & KEY_DDOWN) {
                boatLeave(boat, p);
                strcpy(msg, "You got off the boat");
            } else {
                yaw += boatRow(boat, fwd, side, dt);
                p[0] = boat.x;
                p[1] = boat.y - 0.2f;
                p[2] = boat.z;
            }
            peak = p[1];
            side = fwd = 0;
            down &= ~(KEY_DDOWN | KEY_DUP | KEY_A);
            held &= ~(KEY_DDOWN | KEY_DUP | KEY_A);
        } else if (!inNether && (down & KEY_A) && boatNear(boat, p)) {
            boat.riding = true;
            sitting = false;
            p[0] = boat.x;
            p[1] = boat.y - 0.2f;
            p[2] = boat.z;
            yaw = boat.yaw;
            down &= ~KEY_A;
            held &= ~KEY_A;
            strcpy(msg, "Pad to row, D-pad down to get off");
        }
        // moving or jumping gets you out of your seat
        if (sitting && (side || fwd || (down & (KEY_DUP | KEY_A)) || get(seat[0], seat[1], seat[2]) != seatType)) sitting = false;
        float sy = sinf(yaw), cy = cosf(yaw);
        // hold D-pad down to crouch. in Creative only on the ground, so it still flies you down
        bool crouch = (held & KEY_DDOWN) && !sitting && (!creative || blocked(p[0], p[1] - 0.1f, p[2]));
        // furniture: crouch + R picks it up or puts it down, crouch + L turns it, crouch + START removes it
        if (crouch && (down & (KEY_R | KEY_L | KEY_START))) {
            float from[3] = {p[0], p[1] + 1.25f, p[2]};
            float look[3] = {sy * cosf(pitch), sinf(pitch), cy * cosf(pitch)};
            Hit wall = trace(from, look, 4);
            Pet *aim = carried ? carried : aimedPet(from, look, wall.block && wall.dist < 4 ? wall.dist : 4);
            if (aim && aim->still) {
                if (down & KEY_START) {
                    aim->hidden = true;
                    carried = nullptr;
                    snprintf(msg, sizeof(msg), "Removed %s", aim->name);
                } else if (down & KEY_R) {
                    carried = carried ? nullptr : aim;
                    snprintf(msg, sizeof(msg), carried ? "Moving %s" : "Placed %s", aim->name);
                    playSfx(SFX_PLACE);
                } else if (!carried) aim->yaw += 0.7854f;
                down &= ~(KEY_R | KEY_L | KEY_START);
                held &= ~(KEY_R | KEY_L | KEY_START);
            }
        }
        if (crouch && patOn) { // crouch + A pats instead of jumping
            if (down & KEY_A) {
                float from[3] = {p[0], p[1] + 1.25f, p[2]};
                float look[3] = {sy * cosf(pitch), sinf(pitch), cy * cosf(pitch)};
                Hit wall = trace(from, look, 4);
                Pet *pet = aimedPet(from, look, wall.block && wall.dist < 4 ? wall.dist : 4);
                if (pet && pet->pat <= 0) {
                    pet->pat = PAT_TIME;
                    playSfx(SFX_PAT);
                    snprintf(msg, sizeof(msg), "You patted %s", pet->name);
                }
            }
            down &= ~KEY_A;
            held &= ~KEY_A;
        }
        // elytra: press jump again while in the air
        const bool underFeet = blocked(p[0], p[1] - 0.1f, p[2]);
        if (!gliding && !creative && elytraWorn(gear[0]) && (down & (KEY_DUP | KEY_A)) && !underFeet && !sitting && !boat.riding && !cart.riding &&
            !isWet(get((int)floorf(p[0]), (int)floorf(p[1] + 0.3f), (int)floorf(p[2])))) {
            gliding = true;
            glide = 6;
            boost = 0;
        } else if (gliding && (underFeet || creative || health <= 0 || isWet(get((int)floorf(p[0]), (int)floorf(p[1] + 0.3f), (int)floorf(p[2]))))) gliding = false;
        const bool onHorse = rideMob >= 0 && mobs[rideMob].type != STRIDER;
        float walk = onHorse ? 8 : crouch || scoping ? 2 : 4;
        if (speedTime > 0 && !creative) walk *= 1.4f;
        float nx = p[0] + (sy * fwd + cy * side) * walk * dt;
        float nz = p[2] + (cy * fwd - sy * side) * walk * dt;
        if (gliding) { // you go where you look: down is faster, up spends that speed
            const float top = glide > 18 ? glide - 8 * dt : 18; // rocket speed wears off slowly
            glide -= (sinf(pitch) * 10 + (glide - 6) * 0.2f) * dt;
            glide = glide < 3 ? 3 : glide > top ? top : glide;
            if (boost > 0) boost -= dt, glide = 24;
            nx = p[0] + sy * cosf(pitch) * glide * dt;
            nz = p[2] + cy * cosf(pitch) * glide * dt;
        }
        const float flying = gliding ? glide : 0; // how fast you were before any bump
        const float mx = (nx - p[0]) / 6, mz = (nz - p[2]) / 6; // small steps, so fast flying can't skip through walls
        for (int i = 0; i < 6; i++) {
            // a stair in the way lifts you half a block, if you are standing and there is room
            auto stepUp = [&](float tx, float tz) {
                if (gliding || rideMob >= 0 || boat.riding || cart.riding || !blocked(p[0], p[1] - 0.1f, p[2]) || blocked(tx, p[1] + 0.55f, tz)) return false;
                bool stair = false;
                for (float dx : {-0.25f, 0.25f})
                    for (float dz : {-0.25f, 0.25f}) stair = stair || inStair(tx + dx, p[1] + 0.05f, tz + dz);
                if (stair) p[0] = tx, p[2] = tz, p[1] += 0.55f;
                return stair;
            };
            if (!blocked(p[0] + mx, p[1], p[2])) p[0] += mx;
            else if (!stepUp(p[0] + mx, p[2])) glide = 3, boost = 0; // bumped into something
            if (!blocked(p[0], p[1], p[2] + mz)) p[2] += mz;
            else if (!stepUp(p[0], p[2] + mz)) glide = 3, boost = 0;
        }
        // like Minecraft, flying into a wall hurts, more the faster you were
        if (flying > 12 && glide == 3 && !creative) {
            const int crash = (int)((flying * cosf(pitch) - 12) / 2);
            if (crash > 0) health -= crash, cause = "You flew into a wall", playSfx(SFX_HURT);
        }
        const bool inLava = isLava(p[0], p[1] + 0.1f, p[2]);
        bool swim = inLava || isWet(get((int)floorf(p[0]), (int)floorf(p[1] + 0.3f), (int)floorf(p[2])));
        if (swim) peak = p[1];
        if (creative) vy = (held & (KEY_DUP | KEY_A)) ? 5 : (held & KEY_DDOWN) ? -5 : 0;
        else if (swim) vy = (held & (KEY_DUP | KEY_A)) ? 4 : -1.5f;
        else if (get((int)floorf(p[0]), (int)floorf(p[1] + 0.1f), (int)floorf(p[2])) == VINES ||
                 get((int)floorf(p[0]), (int)floorf(p[1] - 0.2f), (int)floorf(p[2])) == VINES ||
                 ladderAt(p[0], p[1] + 0.1f, p[2]) || ladderAt(p[0], p[1] - 0.2f, p[2])) { // climb vines and ladders
            vy = (held & (KEY_DUP | KEY_A)) ? 3 : (held & KEY_DDOWN) ? -3 : -1; // let go and you slide slowly
            peak = p[1]; // no fall damage
        }
        else if (gliding) {
            // too slow to climb: without a rocket you only come down
            vy = (sinf(pitch) < 0 || boost > 0 || glide > 7 ? sinf(pitch) * glide : 0) - 1.5f;
            peak = p[1]; // no fall damage
        }
        else {
            if ((down & (KEY_DUP | KEY_A)) && blocked(p[0], p[1] - 0.1f, p[2])) vy = onHorse ? 9 : 7;
            vy -= 20 * dt;
        }
        if (sitting || boat.riding || cart.riding) vy = 0;
        if (rideMob >= 0 && p[1] <= LAVA_TOP + 0.01f && isLava(p[0], p[1] - 0.1f, p[2])) { // the strider holds you on top of the lava
            p[1] = LAVA_TOP;
            vy = (down & (KEY_DUP | KEY_A)) ? 7 : 0;
            if (vy > 0) p[1] += 0.02f;
            peak = p[1];
        }
        for (int i = 0; i < 6; i++) {
            const float ny = p[1] + vy * dt / 6;
            if (ny < H && !blocked(p[0], ny, p[2])) p[1] = ny;
            else vy = 0;
        }

        if (potionAsk >= 0) { // drink the potion you tapped
            if (potionAsk == HEAL_POTION && health >= 20) strcpy(msg, "Your health is full");
            else {
                if (potionAsk == HEAL_POTION) health = health + 8 > 20 ? 20 : health + 8, strcpy(msg, "Healed 4 hearts");
                else if (potionAsk == SPEED_POTION) speedTime = 90, strcpy(msg, "Speed for 90 seconds");
                else breathTime = 180, strcpy(msg, "Water breathing for 3 minutes");
                if (!creative) potion[potionAsk]--, savePotions();
                playSfx(SFX_CHIME);
            }
            potionAsk = -1;
        }
        if (speedTime > 0) speedTime -= dt;
        if (breathTime > 0) breathTime -= dt, air = AIR_MAX;
        if (creative) air = AIR_MAX;
        if (!creative) {
            // landing in water never hurts (checked again after moving)
            if (isWet(get((int)floorf(p[0]), (int)floorf(p[1] + 0.1f), (int)floorf(p[2])))) peak = p[1];
            // fall damage: one point per block beyond 3
            if (blocked(p[0], p[1] - 0.1f, p[2])) {
                if (peak - p[1] > 3.5f) { health -= (int)(peak - p[1] - 2.5f) * 2; cause = "You fell from a high place"; playSfx(SFX_HURT); }
                peak = p[1];
            } else if (p[1] > peak) peak = p[1];
            // walking makes you hungry faster
            hungerTime += dt * (side || fwd ? 2 : 1);
            if (hungerTime > 40) { hungerTime = 0; if (hunger > 0) hunger--; }
            healTime += dt;
            if (healTime > 4) {
                healTime = 0;
                if (hunger >= 18 && health > 0 && health < 20) health++;
                else if (hunger == 0 && health > 1) health--;
            }
            if ((skyKind == 1 || skyKind == 2) && !inNether && !inEnd && p[1] < 2) { // fell off into the sky
                peak = p[1];
                if (creative) { memcpy(p, spawn, sizeof(p)); vy = 0; peak = p[1]; }
                else { health = 0; cause = "You fell into the void"; }
            }
            static float burn = 0;
            if (burn > 0) burn -= dt;
            if (rideMob < 0 && isLava(p[0], p[1] + 0.1f, p[2])) {
                peak = p[1];
                if (burn <= 0) {
                    burn = 0.6f;
                    health -= 2;
                    cause = "You fell into lava";
                    redFlash = 1;
                    playSfx(SFX_HURT);
                }
            }
            // breathing: your air runs out while your head is under water
            if (isWet(get((int)floorf(p[0]), (int)floorf(p[1] + 1.25f), (int)floorf(p[2])))) {
                if (air > 0) { air = air > dt ? air - dt : 0; drownWait = 0; }
                else if ((drownWait += dt) >= 1) { // out of air: one heart every second
                    drownWait = 0;
                    health -= 2;
                    cause = "You drowned";
                    redFlash = 1;
                    playSfx(SFX_HURT);
                }
            } else {
                air = air + dt * 8 < AIR_MAX ? air + dt * 8 : AIR_MAX; // catch your breath
                drownWait = 0;
            }
            if (health <= 0 && totemCount() > 0) { // the totem breaks and saves you
                totemCount(-1);
                health = 10;
                air = AIR_MAX;
                if (p[1] <= 1) p[1] = H - 1, vy = 0; // fell into the void: drop back in from the sky
                peak = p[1];
                redFlash = 0;
                snprintf(msg, sizeof(msg), "Your totem saved you! %d left", totemCount());
                playSfx(SFX_CHIME);
                playSfx(SFX_FIREWORK);
            }
            if (health <= 0) { // death screen, then respawn
                bool quit = runDeath(top, bottom, cause);
                leaveNether();
                const bool atBed = wakeAtBed(p);
                if (!atBed) memcpy(p, spawn, sizeof(p));
                if (skyKind && !atBed) { // never come back over a hole
                    const int x = (int)floorf(p[0]), y = (int)floorf(p[1] - 0.1f), z = (int)floorf(p[2]);
                    if (!isCube(get(x, y, z))) map[x][y][z] = DIRT, dirty = true;
                }
                cart.riding = false;
                clearMobs(); clearOrbs(); collectDrops();
                health = hunger = 20;
                air = AIR_MAX;
                speedTime = breathTime = 0;
                xpLevel = xpPoints = 0; // you lose your XP when you die
                strcpy(msg, atBed ? "You died! Back at your bed" : hasBed ? "Bed missing or blocked. At spawn" : "You died! Back at spawn");
                vy = 0;
                peak = p[1];
                sitting = fishing = dragging = false;
                redFlash = 0;
                cause = "You died";
                if (quit) break;
                last = osGetTime();
                continue;
            }
        }

        if ((down & KEY_TOUCH) && (invOpen ? tp.px >= 244 && tp.py < 40 : tp.px >= 168 && tp.px < 216 && tp.py >= 70 && tp.py < 108)) { // CHAT button
            dragging = false;
            SwkbdState kb;
            char in[40] = "";
            swkbdInit(&kb, SWKBD_TYPE_NORMAL, 2, sizeof(in) - 1);
            swkbdSetHintText(&kb, "Message or /help");
            if (swkbdInputText(&kb, in, sizeof(in)) == SWKBD_BUTTON_RIGHT && in[0]) {
                char cmd[40] = "", what[16] = "";
                for (int i = 0; in[i]; i++) cmd[i] = tolower((unsigned char)in[i]);
                const char *c = cmd + 1;
                int n = 64;
                if (cmd[0] != '/') snprintf(msg, sizeof(msg), "<Player> %s", in);
                else if (!strncmp(c, "gamemode", 8) || !strncmp(c, "game mode", 9)) {
                    if (strstr(c, "survival")) { creative = false; peak = p[1]; strcpy(msg, "Game mode: Survival"); }
                    else if (strstr(c, "creative")) { creative = true; strcpy(msg, "Game mode: Creative"); }
                    else strcpy(msg, "Use /gamemode survival or creative");
                } else if (!strcmp(c, "heal")) {
                    health = hunger = 20;
                    strcpy(msg, "Healed");
                } else if (!strcmp(c, "spawn")) {
                    sitting = false;
                    leaveNether();
                    memcpy(p, spawn, sizeof(p));
                    vy = 0;
                    peak = p[1];
                    strcpy(msg, "Back at spawn");
                } else if (sscanf(c, "give %15s %d", what, &n) >= 1) {
                    strcpy(msg, "Unknown block name");
                    for (int i = GRASS; i < TYPES; i++) {
                        if (i > MICROWAVE && i != DOOR && i != CHEST) continue;
                        char low[16] = "";
                        for (int k = 0; names[i][k]; k++) low[k] = tolower((unsigned char)names[i][k]);
                        if (!strcmp(what, low) && n > 0) {
                            have[i] += n > 999 ? 999 : n;
                            snprintf(msg, sizeof(msg), "Gave %s", names[i]);
                        }
                    }
                } else if (!strncmp(c, "water", 5)) {
                    fancyWater = !strstr(c, "off");
                    makeTexture(&tex, rgb);
                    startIcons(&tex);
                    dirty = true;
                    strcpy(msg, fancyWater ? "Water shader on" : "Water shader off");
                } else if (!strncmp(c, "safe", 4)) { // /safe 0 to 5, used the next time the world opens
                    const char *digit = strpbrk(c, "012345");
                    if (digit) {
                        safeLevel = *digit - '0';
                        if (FILE *f = fopen("sdmc:/3ds/BlockWorld3D/safe6.txt", "w")) {
                            fprintf(f, "%d 0\n", safeLevel);
                            fclose(f);
                        }
                        strcpy(msg, "Save & Quit, then open again");
                    } else strcpy(msg, "Use /safe 0 to 5");
                } else if (!strncmp(c, "wind", 4)) {
                    windOn = !strstr(c, "off");
                    dirty = true;
                    strcpy(msg, windOn ? "Waving plants on" : "Waving plants off");
                } else if (!strncmp(c, "weather", 7)) {
                    int to = strstr(c, "storm") ? 2 : strstr(c, "rain") ? 1 : strstr(c, "sun") ? 0 : -1;
                    if (to < 0) strcpy(msg, "Use /weather sunny, rain or storm");
                    else {
                        weather = to;
                        weatherTime = 120;
                        boltTime = 2;
                        strcpy(msg, to == 0 ? "Sunny now" : to == 1 ? "Rain it is" : "Storm time!");
                    }
                } else if (!strncmp(c, "time", 4)) {
                    if (strstr(c, "sunrise")) { dayTime = DAY * 0.02f; strcpy(msg, "Sunrise: look east"); }
                    else if (strstr(c, "sunset")) { dayTime = DAY * 0.47f; strcpy(msg, "Sunset: look west"); }
                    else if (strstr(c, "night")) { dayTime = DAY * 0.75f; strcpy(msg, "Time set to night"); }
                    else if (strstr(c, "day")) { dayTime = DAY * 0.25f; strcpy(msg, "Time set to day"); }
                    else strcpy(msg, "Use /time set day or night");
                } else if (!strcmp(c, "autumn")) {
                    if (inNether) strcpy(msg, "Go back home first");
                    else {
                        autumnForest(seed, p[0], p[2]);
                        dirty = true;
                        strcpy(msg, "Autumn is here!");
                    }
                } else if (!strcmp(c, "lavender")) {
                    if (inNether) strcpy(msg, "Go back home first");
                    else {
                        lavenderFields(seed, p[0], p[2]);
                        dirty = true;
                        strcpy(msg, "Lavender everywhere!");
                    }
                } else if (!strcmp(c, "nowall")) { // turns the stone wall in front of you into a low grassy slope
                    int base = (int)floorf(p[1]) - 1, cut = 0;
                    if (base < 6) base = 6; // never below the water
                    for (int x = 0; x < W && !inNether; x++)
                        for (int z = 0; z < D; z++) {
                            const float dx = x + 0.5f - p[0], dz = z + 0.5f - p[2], far = sqrtf(dx * dx + dz * dz);
                            if (far > 24 || dx * sinf(yaw) + dz * cosf(yaw) < 0) continue; // only ahead of you
                            const int limit = base + 1 + (int)(far / 4);
                            bool lowered = false;
                            for (int y = limit + 1; y < H; y++) { // bottom up, so trees on the wall go too
                                const int b = map[x][y][z];
                                const bool ground = (b == STONE && !off[x][y][z]) || b == DIRT || b == GRASS;
                                const bool onTop = lowered && (b == WOOD || b == LOGP || b == LEAF || b == LEAFP || b == ROSE || b == DAISY || b == BLOOM || b == VINES);
                                if (!ground && !onTop) continue;
                                map[x][y][z] = AIR;
                                off[x][y][z] = 0;
                                lowered = true;
                                cut++;
                            }
                            if (lowered && limit < H && (map[x][limit][z] == DIRT || (map[x][limit][z] == STONE && !off[x][limit][z])))
                                map[x][limit][z] = GRASS;
                        }
                    if (cut) dirty = true;
                    strcpy(msg, cut ? "The wall is gone!" : "No wall in front of you");
                } else if (!strcmp(c, "totem")) {
                    if (totemCount() >= 9) strcpy(msg, "You can only carry 9 totems");
                    else if (!creative && gems.diamonds < 5) strcpy(msg, "A totem costs 5 diamonds");
                    else {
                        if (!creative) gems.diamonds -= 5, saveGems();
                        totemCount(1);
                        snprintf(msg, sizeof(msg), "Totem ready! You have %d", totemCount());
                    }
                } else if (!strncmp(c, "flag", 4)) {
                    const char *code[6] = {"ph", "us", "jp", "de", "ru", "nl"};
                    int kind = 0;
                    while (kind < 6 && strcmp(c + 4, code[kind])) kind++;
                    const float from[3] = {p[0], p[1] + 1.6f, p[2]};
                    const float look[3] = {sinf(yaw) * cosf(pitch), sinf(pitch), cosf(yaw) * cosf(pitch)};
                    const Hit wall = trace(from, look, 5);
                    const int dx = wall.cell[0] - wall.prev[0], dz = wall.cell[2] - wall.prev[2];
                    if (kind == 6) strcpy(msg, "Use /flagph us jp de ru or nl");
                    else if (!wall.block || !isCube(wall.block) || wall.cell[1] != wall.prev[1] || get(wall.prev[0], wall.prev[1], wall.prev[2]) != AIR)
                        strcpy(msg, "Aim at the side of a block");
                    else {
                        map[wall.prev[0]][wall.prev[1]][wall.prev[2]] = RUG;
                        off[wall.prev[0]][wall.prev[1]][wall.prev[2]] = 40 + kind * 4 + (dz == 1 ? 0 : dx == 1 ? 1 : dz == -1 ? 2 : 3);
                        dirty = true;
                        strcpy(msg, "Flag placed!");
                        playSfx(SFX_PLACE);
                    }
                } else if (!strcmp(c, "village")) { // builds one in front of you, replacing what is there
                    buildVillage((int)(p[0] + sinf(yaw) * 14), (int)(p[2] + cosf(yaw) * 14));
                    saveVillage(seed);
                    while (p[1] < H - 2 && blocked(p[0], p[1], p[2])) p[1] += 1;
                    peak = p[1];
                    dirty = true;
                    strcpy(msg, "A village appeared!");
                } else if (!strcmp(c, "dog") || !strcmp(c, "wolf")) {
                    if (inNether) strcpy(msg, "No wolves in the Nether");
                    else strcpy(msg, addDog(p[0] + sinf(yaw) * 3, p[2] + cosf(yaw) * 3) ? "A wolf! Look at it and press A" : "No room for another wolf");
                } else if (!strcmp(c, "boat")) {
                    if (inNether) strcpy(msg, "No boats in the Nether");
                    else if (boat.riding) strcpy(msg, "You are already in the boat");
                    else strcpy(msg, boatPlace(boat, p, yaw) ? "Boat ready! Go near it and press A" : "Face some water first");
                } else if (!strcmp(c, "end")) { // to the dragon, or back home
                    if (inEnd) {
                        leaveNether();
                        strcpy(msg, "Back home!");
                    } else if (inNether) strcpy(msg, "Leave the Nether first");
                    else {
                        endYaw = yaw;
                        enterEnd(p, yaw);
                        clearMobs(); clearOrbs(); collectDrops();
                        strcpy(msg, "The End: break the crystals first!");
                        playSfx(SFX_THUNDER);
                    }
                    sitting = fishing = boat.riding = cart.riding = false;
                    vy = 0;
                    peak = p[1];
                    dirty = true;
                } else if (!strcmp(c, "sethome") || !strcmp(c, "home")) { // one home for each world, in the Overworld
                    char path[64];
                    snprintf(path, sizeof(path), "sdmc:/3ds/BlockWorld3D/w%u.home", seed);
                    float at[3];
                    if (inNether || inEnd) strcpy(msg, "Home only works in the Overworld");
                    else if (c[0] == 's') {
                        FILE *f = fopen(path, "w");
                        const bool ok = f && fprintf(f, "%f %f %f\n", p[0], p[1], p[2]) > 0;
                        if (f) fclose(f);
                        strcpy(msg, ok ? "Home set here!" : "Could not save your home");
                    } else {
                        FILE *f = fopen(path, "r");
                        const bool ok = f && fscanf(f, "%f %f %f", &at[0], &at[1], &at[2]) == 3;
                        if (f) fclose(f);
                        if (!ok) strcpy(msg, "No home yet. Use /sethome");
                        else {
                            for (int i = 0; i < 3; i++) p[i] = at[i];
                            while (p[1] < H - 2 && blocked(p[0], p[1], p[2])) p[1] += 1; // not inside a block
                            peak = p[1]; // no fall damage from the jump
                            vy = 0;
                            sitting = fishing = boat.riding = cart.riding = false;
                            dirty = true;
                            strcpy(msg, "Welcome home!");
                        }
                    }
                } else if (!strcmp(c, "help")) strcpy(msg, "/give /time /weather /sethome /home /end");
                else strcpy(msg, "Unknown command. Try /help");
                if (cmd[0] != '/') { // chat: show it all (msg is too short for long lines)
                    char line[64];
                    snprintf(line, sizeof(line), "<Player> %s", in);
                    bw::chatAdd(line, C2D_Color32(255, 255, 255, 255));
                    if (bw::smileyOn()) bw::smileyHear(cmd, inNether || sinf(dayTime / DAY * 6.2832f) < 0);
                } else { // command: what you typed, then the answer
                    bw::chatAdd(in, C2D_Color32(180, 180, 180, 255));
                    if (strcmp(msg, "Healed")) bw::chatAdd(msg, C2D_Color32(255, 232, 130, 255)); // /heal stays quiet
                }
            }
            last = osGetTime();
        }

        // put the tool or food away when a block is picked, or when it runs out
        if (hand >= 0) {
            int *counts[13] = {&pickaxe, &hoe, &sticks, &cookedFish, &bread, &bakedPotato, &baked, &apples,
                                  &veg[3], &veg[2], &veg[0], &veg[1], &fish};
            if (pick != handPick || (hand < 13 && *counts[hand] <= 0) ||
                (hand >= MCFOOD_HAND && hand < SWEET_HAND && !creative && mcFood[hand - MCFOOD_HAND] <= 0) ||
                (hand >= TREAT && hand < ROCKET_HAND && !creative && gear[2 + hand - TREAT] <= 0) ||
                (hand >= SWEET_HAND && !creative && sweetCount(hand - SWEET_HAND) <= 0)) hand = -1;
        }
        // break / place
        float eye[3] = {p[0], p[1] + (rideMob >= 0 ? 2.2f : crouch || boat.riding || cart.riding ? 1.25f : 1.6f), p[2]};
        if (sitting) { // only the camera moves, so standing up puts you back where you were
            eye[0] = seat[0] + 0.5f;
            eye[1] = seat[1] + 1.25f;
            eye[2] = seat[2] + 0.5f;
            if (seatType == ROCKER) {
                float rock = sinf((now % 6283) / 500.0f);
                eye[0] += sinf(seatYaw) * 0.08f * rock;
                eye[2] += cosf(seatYaw) * 0.08f * rock;
                eye[1] += 0.02f * rock;
            }
        }
        if (get((int)floorf(p[0]), (int)floorf(p[1] + 0.5f), (int)floorf(p[2])) == PORTAL) {
            portalTime += dt;
            if (!portalUsed && !sitting && portalTime > (creative ? 0.3f : 1.5f)) {
                if (inEnd) leaveNether();
                else usePortal(p);
                if (inNether && !inEnd) earn(ACH_NETHER);
                clearMobs(); clearOrbs(); collectDrops();
                portalUsed = dirty = true;
                fishing = false;
                vy = 0;
                peak = p[1];
                memcpy(eye, p, sizeof(float) * 3);
                eye[1] += 1.6f;
                playSfx(SFX_THUNDER);
                strcpy(msg, inNether ? "Welcome to the Nether!" : "Back home!");
            }
        } else { portalTime = 0; portalUsed = false; }
        float cps = cosf(pitch), sps = sinf(pitch);
        float aim[3] = {sy * cps, sps, cy * cps};
        Hit h = trace(eye, aim, 5);
        // buckets: R scoops water or lava with an empty one, or pours a full one
        if ((down & KEY_R) && hand >= BUCKET_HAND && hand <= BUCKET_HAND + 2 && !inEnd) {
            const int held3 = hand - BUCKET_HAND;
            int now = -1; // what the bucket holds afterwards
            if (held3 == 0) {
                for (float t = 0.3f; t < 5 && now < 0; t += 0.1f) {
                    const float x = eye[0] + aim[0] * t, y = eye[1] + aim[1] * t, z = eye[2] + aim[2] * t;
                    if (x < 0 || y < 1 || z < 0 || x >= W || y >= H || z >= D) break;
                    const int bx = (int)x, by = (int)y, bz = (int)z;
                    if (get(bx, by, bz) == WATER) {
                        map[bx][by][bz] = AIR;
                        dirty = true;
                        now = 1;
                    } else if (isLava(x, y, z)) {
                        if (Pool *q = poolAt(bx, by, bz)) q->used = 0; // the Nether's own lava never runs out
                        now = 2;
                    } else if (get(bx, by, bz) != AIR) break;
                }
                if (now < 0) strcpy(msg, "Aim at water or lava");
                else strcpy(msg, now == 1 ? "You got water" : "You got lava");
            } else if (h.block) {
                const int bx = h.prev[0], by = h.prev[1], bz = h.prev[2];
                const bool me = bx == (int)p[0] && bz == (int)p[2] && (by == (int)p[1] || by == (int)(p[1] + 1));
                if (bx < 0 || by < 1 || bz < 0 || bx >= W || by >= H || bz >= D || get(bx, by, bz) != AIR || (held3 == 2 && me))
                    strcpy(msg, "You cannot pour it there");
                else if (held3 == 1) {
                    if (inNether) strcpy(msg, "The water turned into steam");
                    else {
                        map[bx][by][bz] = WATER;
                        off[bx][by][bz] = 0;
                        dirty = true;
                        strcpy(msg, "You poured water");
                    }
                    now = 0;
                } else {
                    Pool *q = poolAt(bx, by, bz);
                    for (Pool &o : pools)
                        if (!q && !o.used) q = &o;
                    if (q) {
                        *q = {1, (short)bx, (short)by, (short)bz, (short)inNether};
                        now = 0;
                        strcpy(msg, "You poured lava. Careful, it's hot!");
                    } else strcpy(msg, "Too much lava already. Scoop some up");
                }
            }
            if (now >= 0) {
                playSfx(SFX_PLACE);
                if (!creative) buckets[held3]--, buckets[now]++;
                hand = BUCKET_HAND + now;
            }
            down &= ~KEY_R;
            held &= ~KEY_R;
        }
        scoping = hand == SPYGLASS_HAND && (held & KEY_R) && !invOpen && !viewMode;
        if (hand == SPYGLASS_HAND) down &= ~KEY_R, held &= ~KEY_R;
        const bool aimCake = h.block == RUG && isCake(rugMark(h.cell[0], h.cell[1], h.cell[2]));
        if (aimCake && !crouch && !sitting && (down & KEY_R)) { // one slice from a cake that is set down
            const int x = h.cell[0], y = h.cell[1], z = h.cell[2];
            if (hunger >= 20 && !creative) strcpy(msg, "You're not hungry");
            else {
                hunger = hunger + 2 > 20 ? 20 : hunger + 2;
                playSfx(SFX_EAT);
                if (++off[x][y][z] >= CAKEOFF + CAKESLICES) map[x][y][z] = AIR, off[x][y][z] = 0;
                dirty = true;
            }
            down &= ~KEY_R;
        }
        // eating: hold R until the munching is done, like a real snack
        {
            int *food[10] = {&cookedFish, &bread, &bakedPotato, &baked, &apples, &veg[3], &veg[2], &veg[0], &veg[1], &fish};
            int value = 0, *stack = nullptr;
            if (hand >= 3 && hand < 13) { value = foodValue[hand - 3]; stack = food[hand - 3]; }
            if (hand >= TREAT && hand < ROCKET_HAND && hand != CAKE_HAND) { value = treats[hand - TREAT].food; stack = &gear[2 + hand - TREAT]; }
            // baked sweet potato: eat it too, unless R is feeding a cat (seeds are only for planting)
            if (hand >= MCFOOD_HAND && hand < SWEET_HAND) { value = mcFoodValue[hand - MCFOOD_HAND]; stack = &mcFood[hand - MCFOOD_HAND]; }
            if (hand == SWEET_HAND + 1) {
                if (!sweetAimCat(eye, aim)) {
                    value = 6;
                    stack = &sweet.cooked;
                }
            }
            if (value && (hunger < 20 || creative) && !sitting && (held & KEY_R) && !aimCake && h.block != BED && !railMode && !decoMode) {
                if (eating == 0) playSfx(SFX_EAT); // once per snack
                eating += dt;
                if (eating >= 1.6f) {
                    eating = 0;
                    if (!creative) (*stack)--;
                    hunger = hunger + value > 20 ? 20 : hunger + value;
                    if (hand == MCFOOD_HAND) health = 20; // golden apple heals you
                    snprintf(msg, sizeof(msg), "Yum! %s", hand >= SWEET_HAND ? "Sweet potato" : handNames[hand]);
                }
            } else {
                if (eating > 0) stopSfx(SFX_EAT); // let go early
                eating = 0;
            }
        }
        carryFurniture(p, yaw);
        if (!inNether) updatePets(dt), updateSweet(dt);
        redFlash = redFlash > dt * 2 ? redFlash - dt * 2 : 0;
        {
            int attacker = SLIME;
            if (smileyOn()) updateSmiley(dt, p, yaw, inNether || sinf(dayTime / DAY * 6.2832f) < 0);
            if (mobNewsOn()) updateMobNews(dt, p);
            int damage = inEnd ? 0 : updateMobs(dt, p, creative ? 0 : diff, inNether || sinf(dayTime / DAY * 6.2832f) < 0, attacker);
            if (rideMob >= 0) { // the strider stays under you
                Mob &m = mobs[rideMob];
                m.x = p[0], m.y = p[1], m.z = p[2], m.yaw = yaw, m.vy = 0;
                static float gait = 0;
                gait = fwd || side ? gait + dt * 10 : 0;
                m.stride = gait;
            }
            if (!blocked(p[0] + shove[0], p[1], p[2])) p[0] += shove[0];
            if (!blocked(p[0], p[1], p[2] + shove[1])) p[2] += shove[1];
            if (damage) {
                soak += damage * (100 - armorBlock(gear[1])) / 100.0f; // armor takes some of the hit
                health -= (int)soak;
                soak -= (int)soak;
                cause = attacker == CREEPER ? "A creeper blew you up" : attacker <= SKELETON ? mobDeaths[attacker] : "An animal got you";
                redFlash = 1;
                sitting = false;
                strcpy(msg, "Ouch! Press L to fight back");
                playSfx(SFX_HURT);
            }
            if (const int dark = updateShadow(dt, p, creative || diff == 0, msg, sizeof(msg))) {
                health -= dark;
                cause = "The Shadow caught you";
                redFlash = 1;
                sitting = false;
            }
            // breaks the blocks around a creeper or TNT. TNT caught in it gets lit
            auto blast = [&](int bx, int by, int bz) {
                auto wipe = [&](int x, int y, int z) {
                    takeRail(x, y, z, false);
                    takeDeco(x, y, z, false, have);
                    map[x][y][z] = AIR;
                    off[x][y][z] = 0;
                };
                for (int x = bx - 2; x <= bx + 2; x++)
                    for (int z = bz - 2; z <= bz + 2; z++)
                        for (int y = by - 2; y <= by + 2; y++) {
                            if (x < 0 || z < 0 || x >= W || z >= D || y < 1 || y >= H) continue;
                            if ((x - bx) * (x - bx) + (y - by) * (y - by) + (z - bz) * (z - bz) > 5) continue;
                            const int b = map[x][y][z], up = get(x, y + 1, z);
                            if (!b || isWet(b) || b == OBSIDIAN || b == PORTAL || b == CHEST || isDoor(b) || up == CHEST || isDoor(up)) continue;
                            if (b == TNT) {
                                bool already = false;
                                for (int i = 0; i < fusedN; i++) already = already || (fused[i].x == x && fused[i].y == y && fused[i].z == z);
                                if (already) continue;
                                if (fusedN < 16) { fused[fusedN++] = {x, y, z, 0.2f + rand() % 5 * 0.1f}; continue; }
                            }
                            wipe(x, y, z);
                            if (y + 1 < H && up && up != TNT && !isCube(up) && !isWet(up)) wipe(x, y + 1, z); // nothing left floating
                        }
                saveRails(seed);
                saveDeco(seed);
                strcpy(msg, "BOOM!");
                dirty = true;
            };
            if (boom) {
                boom = false;
                blast((int)floorf(boomAt[0]), (int)floorf(boomAt[1]), (int)floorf(boomAt[2]));
                playSfx(SFX_BREAK);
            }
            for (int i = 0; i < fusedN;) { // lit TNT: blink, then blow up
                Fused &f = fused[i];
                if (map[f.x][f.y][f.z] != TNT) { fused[i] = fused[--fusedN]; continue; }
                f.t -= dt;
                const unsigned char flash = f.t > 0 && (int)(f.t * 3) % 2;
                if (off[f.x][f.y][f.z] != flash) off[f.x][f.y][f.z] = flash, dirty = true;
                if (f.t > 0) { i++; continue; }
                const Fused go = f;
                fused[i] = fused[--fusedN];
                map[go.x][go.y][go.z] = AIR;
                blast(go.x, go.y, go.z);
                playSfx(SFX_FIREWORK);
                const float cx = go.x + 0.5f, cy = go.y + 0.5f, cz = go.z + 0.5f;
                for (Mob &m : mobs) {
                    if (!m.alive || hypotf(hypotf(m.x - cx, m.z - cz), m.y + 0.5f - cy) > 4) continue;
                    m.hp -= 12, m.hurt = 0.25f, m.vy = 7;
                    if (m.hp <= 0) m.alive = false;
                }
                const float away = hypotf(hypotf(p[0] - cx, p[2] - cz), p[1] + 0.9f - cy);
                if (!creative && away < 4.5f) {
                    soak += (4.5f - away) * 3 * (100 - armorBlock(gear[1])) / 100.0f;
                    health -= (int)soak;
                    soak -= (int)soak;
                    cause = "You were blown up by TNT";
                    redFlash = 1;
                    playSfx(SFX_HURT);
                }
            }
            if (inEnd) {
                int burn = updateDragon(dt, p, creative ? 0 : diff);
                if (p[1] < 4) { // fell off the island
                    p[0] = W / 2 + 0.5f; p[1] = 9.01f; p[2] = D / 2 + 20.5f;
                    vy = 0;
                    peak = p[1];
                    if (!creative) burn += 6;
                    strcpy(msg, "You fell into the void!");
                }
                if (burn) {
                    soak += burn * (100 - armorBlock(gear[1])) / 100.0f;
                    health -= (int)soak;
                    soak -= (int)soak;
                    cause = "The Ender Dragon got you";
                    redFlash = 1;
                    sitting = false;
                    playSfx(SFX_HURT);
                }
            }
            const char *who = nullptr;
            int bite = inNether ? 0 : petAttacks(dt, p, creative ? 0 : diff, who);
            if (bite) {
                static char how[48];
                snprintf(how, sizeof(how), "%s got you", who);
                soak += bite * (100 - armorBlock(gear[1])) / 100.0f;
                health -= (int)soak;
                soak -= (int)soak;
                cause = how;
                redFlash = 1;
                sitting = false;
                strcpy(msg, "Ouch! Press L to fight back");
                playSfx(SFX_HURT);
            }
        }
        Pet *scary = (down & KEY_L) ? aimedPet(eye, aim, h.block && h.dist < 4 ? h.dist : 4) : nullptr;
        if (scary && scary->bad) { // hit an add-on monster
            scary->hp -= hand == 13 ? swordDamage(gear[1]) : pickaxe ? 4 : 2;
            scary->vy = 4;
            if (scary->hp <= 0) {
                scary->hidden = true;
                dropXp(p[0] + aim[0] * 2, p[1] + 1, p[2] + aim[2] * 2, 5);
                snprintf(msg, sizeof(msg), "Defeated %s!", scary->name);
                playSfx(SFX_COIN);
            } else playSfx(SFX_BREAK);
            down &= ~KEY_L;
        }
        // R opens a crafting table, a furnace or an enchanting table
        if (invTab >= 8 && !invOpen) invTab = 5;
        if ((down & KEY_R) && !crouch && h.block) {
            if (int kind = stationAt(h.cell[0], h.cell[1], h.cell[2])) {
                invOpen = true;
                invTab = kind == BREW_STAND ? 10 : kind == FURNACE ? 8 : kind == ENCHANT_TABLE ? 9 : 5;
                invNote = "";
                down &= ~KEY_R;
                held &= ~KEY_R;
            }
        }
        // a named tag goes on one of your dogs
        if (!inNether && tagName[0] && (down & (KEY_A | KEY_R))) {
            const int pup = aimedDog(eye, aim, h.block && h.dist < 3.5f ? h.dist : 3.5f);
            if (pup >= 0 && dogs[pup].tame) {
                strcpy(dogName[pup], tagName);
                snprintf(msg, sizeof(msg), "Say hello to %s!", tagName);
                tagName[0] = 0;
                saveDogs(seed);
                saveDeco(seed);
                down &= ~(KEY_A | KEY_R);
                held &= ~(KEY_A | KEY_R);
            }
        }
        // collars: hold a rose, daisy or bloom and press R on your wolf
        if (!inNether && (down & KEY_R) && hand < 0 && (pick == ROSE || pick == DAISY || pick == BLOOM)) {
            const int pup = aimedDog(eye, aim, h.block && h.dist < 3.5f ? h.dist : 3.5f);
            if (pup >= 0 && dogs[pup].tame) {
                const int color = pick == ROSE ? 0 : pick == DAISY ? 1 : 2;
                if (dogCollar[pup] == color) strcpy(msg, "The collar is already that color");
                else if (!creative && have[pick] <= 0) strcpy(msg, "You're out of that flower");
                else {
                    dogCollar[pup] = color;
                    if (!creative) have[pick]--;
                    strcpy(msg, "New collar color!");
                    playSfx(SFX_CRAFT);
                    saveDogs(seed);
                }
                down &= ~KEY_R;
                held &= ~KEY_R;
            }
        }
        // dogs: A gives a wild one a bone, or tells yours to sit or stand
        if (!inNether) {
            int pup = (down & (KEY_A | KEY_L)) ? aimedDog(eye, aim, h.block && h.dist < 3.5f ? h.dist : 3.5f) : -1;
            if (pup >= 0) {
                Dog &d = dogs[pup];
                if (down & KEY_A) {
                    if (d.tame) {
                        d.sit = !d.sit;
                        strcpy(msg, d.sit ? "Sit! Good wolf" : "Come on, boy!");
                    } else if (rand() % 3 == 0) {
                        d.tame = true;
                        strcpy(msg, "Tamed! You have a new wolf");
                        playSfx(SFX_COIN);
                    } else strcpy(msg, "You gave a bone... try again");
                    saveDogs(seed);
                }
                down &= ~(KEY_A | KEY_L); // dogs are never hurt
                held &= ~(KEY_A | KEY_L);
            }
            updateDogs(p, !sitting && !boat.riding && !cart.riding && blocked(p[0], p[1] - 0.1f, p[2]), dt);
            dogTimer += dt;
            if (dogTimer > 5) { dogTimer = 0; saveDogs(seed); }
        }
        // A feeds the animal you are looking at
        if (down & KEY_A) {
            const int a = aimedMob(eye, aim, h.block && h.dist < 4 ? h.dist : 4);
            if (a >= 0)
                if (const char *said = feedAnimal(mobs[a], wheat, veg[0], seeds, creative)) {
                    strcpy(msg, said);
                    if (!strncmp(said, "Love", 4)) earn(ACH_FEED);
                    down &= ~KEY_A;
                    held &= ~KEY_A;
                }
        }
        if (inEnd && (down & KEY_L)) {
            int got = hitDragon(eye, aim, hand == 13 ? swordDamage(gear[1]) : pickaxe ? 4 : 2); // 13 = sword
            if (got == 3) {
                snprintf(msg, sizeof(msg), "Crystal destroyed! %d left", endCrystals());
                playSfx(SFX_THUNDER);
            } else if (got == 1) {
                snprintf(msg, sizeof(msg), "Ender Dragon: %d/%d", dragon.hp, DRAGON_HP);
                playSfx(SFX_BREAK);
            } else if (got == 2) {
                earn(ACH_DRAGON);
                coins += 100;
                dropXp(p[0], p[1] + 3, p[2], 500);
                saveShop();
                strcpy(msg, "You won! +100 coins. Use the portal");
                playSfx(SFX_COIN);
                dirty = true;
            }
            if (got) { down &= ~KEY_L; held &= ~KEY_L; }
        }
        if (gunReady && (down & KEY_L)) { // shoot: far reach, blocks stop the bullet
            gunKick = 0.2f;
            playSfx(SFX_BREAK);
            if (shootShadow(eye, aim, msg, sizeof(msg))) { down &= ~KEY_L; held &= ~KEY_L; }
            const Hit wall = trace(eye, aim, 20);
            const int shot = aimedMob(eye, aim, wall.block ? wall.dist : 20);
            if (shot >= 0) {
                Mob &m = mobs[shot];
                m.hp -= 8;
                m.hurt = 0.25f;
                if (isVillager(m.type)) playSfx(SFX_VILLAGER);
                if (m.hp <= 0) {
                    m.alive = false;
                    dropXp(m.x, m.y + 0.6f, m.z, isVillager(m.type) ? 0 : 5);
                    if (hostile(m.type)) boneMeal += 3;
                    snprintf(msg, sizeof(msg), "Defeated: %s!", mobNames[m.type]);
                }
                down &= ~KEY_L;
                held &= ~KEY_L;
            }
        }
        if (katanaReady && (down & KEY_L)) { katanaSwing = 0.3f; playSfx(SFX_BREAK); }
        const float reach = katanaReady ? 5 : 4;
        int foe = (down & KEY_L) ? aimedMob(eye, aim, h.block && h.dist < reach ? h.dist : reach) : -1;
        if (foe >= 0) { // hit the mob instead of breaking a block
            Mob &m = mobs[foe];
            m.hp -= katanaReady ? 8 : hand == 13 ? swordDamage(gear[1]) : pickaxe ? 4 : 2; // 13 = sword
            m.hurt = 0.25f;
            if (isVillager(m.type)) playSfx(SFX_VILLAGER);
            m.vy = 4;
            float bx = m.x + sy * 0.5f, bz = m.z + cy * 0.5f; // knockback
            if (!swims(m.type) && !blocked(bx, m.y, bz)) { m.x = bx; m.z = bz; }
            if (m.hp <= 0) {
                m.alive = false;
                dropXp(m.x, m.y + 0.6f, m.z, isVillager(m.type) ? 0 : 5);
                if (hostile(m.type)) boneMeal += 3; // monsters drop bone meal
                snprintf(msg, sizeof(msg), "Defeated: %s!", mobNames[m.type]);
                playSfx(SFX_COIN);
            } else {
                playSfx(SFX_BREAK);
                if (const char *lost = popLimb(m)) snprintf(msg, sizeof(msg), "Pop! %s lost %s", mobNames[m.type], lost);
            }
            down &= ~KEY_L;
        }
        if (h.block == FARMLAND && (down & (KEY_DLEFT | KEY_DRIGHT))) { // choose what to plant
            const int kinds = sweetOn ? 6 : 5;
            seedPick = (seedPick + ((down & KEY_DRIGHT) ? 1 : kinds - 1)) % kinds;
            if (seedPick == SWEET_PICK) snprintf(msg, sizeof(msg), "Plant: Sweet potato (%d)", sweet.raw);
            else snprintf(msg, sizeof(msg), "Plant: %s (%d)", names[CROP + seedPick], *stock[seedPick]);
            down &= ~(KEY_DLEFT | KEY_DRIGHT);
        }
        if (creative) {
            if (down & KEY_DLEFT) pick = pick == GRASS ? TYPES - 1 : pick == DOOR ? MICROWAVE : pick == PLANKP ? CHEST : pick - 1;
            if (down & KEY_DRIGHT) pick = pick == TYPES - 1 ? GRASS : pick == CHEST ? PLANKP : pick == MICROWAVE ? DOOR : pick + 1;
            if (pick == GAP || pick == PORTALID) pick = (down & KEY_DLEFT) ? GAP - 1 : MORE; // not blocks
        } else if (barN && (down & (KEY_DLEFT | KEY_DRIGHT))) {
            int at = 0;
            for (int i = 0; i < barN; i++)
                if (bar[i] == pick) at = i;
            pick = bar[(at + (down & KEY_DRIGHT ? 1 : barN - 1)) % barN];
        }
        if ((down & KEY_START) && h.block == FARMLAND
            && ((!inNether && sweetUse(h.cell, hand == SWEET_HAND ? SWEET_PICK : seedPick, creative, msg, sizeof(msg))) || seedPick == SWEET_PICK || hand == SWEET_HAND))
            down &= ~KEY_START;
        const bool potatoHeld = hand == SWEET_HAND || hand == SWEET_HAND + 1;
        if (sweetOn && !inNether && ((down & KEY_A) || (potatoHeld && (down & (KEY_R | KEY_START))))) {
            if (Pet *cat = sweetAimCat(eye, aim)) { // a cat comes before planting
                sweetFeed(cat, hand == SWEET_HAND, creative, msg, sizeof(msg));
                down &= ~(KEY_A | KEY_R | KEY_START);
                held &= ~(KEY_A | KEY_R | KEY_START);
            }
        }
        // pointing at the plant itself counts, not only at its soil
        int sweetSoil[3];
        if (!inNether && (down & (KEY_L | KEY_R | KEY_START)) && sweetAimPlot(eye, aim, h.block ? h.dist : 5, sweetSoil)) {
            h.block = FARMLAND;
            memcpy(h.cell, sweetSoil, sizeof(sweetSoil));
            if (hand != BONE_HAND || !(down & (KEY_R | KEY_START))) { // harvest or check, the plant is never just removed
                sweetUse(h.cell, seedPick, creative, msg, sizeof(msg));
                down &= ~(KEY_L | KEY_R | KEY_START);
                held &= ~(KEY_L | KEY_R | KEY_START);
            }
        }
        // bone meal: crops and sweet potatoes grow a big step, grass sprouts flowers
        if ((down & (KEY_R | KEY_START)) && hand == BONE_HAND && !inNether) {
            const int x = h.cell[0], y = h.cell[1], z = h.cell[2];
            SweetPlot *plot = h.block == FARMLAND ? sweetPlotAt(x, y + 1, z) : nullptr;
            bool used = false;
            if (isCrop(h.block) && off[x][y][z] < RIPE) {
                const int grown = off[x][y][z] + 30 + rand() % 31;
                off[x][y][z] = grown > RIPE ? RIPE : grown;
                used = true;
            } else if (isSapling(rugMark(x, y, z))) {
                used = growSapling(x, y, z);
            } else if (plot && plot->grown < SWEET_RIPE) {
                plot->grown += 30 + rand() % 31;
                used = true;
            } else if (h.block == GRASS) {
                for (int i = -2; i <= 2; i++)
                    for (int k = -2; k <= 2; k++)
                        if (get(x + i, y, z + k) == GRASS && y + 1 < H && !get(x + i, y + 1, z + k) && rand() % 4 == 0) {
                            map[x + i][y + 1][z + k] = rand() % 2 ? ROSE : DAISY;
                            used = true;
                        }
            }
            if (used) {
                if (!creative) boneMeal--;
                dirty = true;
                playSfx(SFX_PLACE);
                strcpy(msg, "Bone meal!");
                down &= ~(KEY_R | KEY_START);
                held &= ~(KEY_R | KEY_START);
            }
        }
        // holding the hoe (item 1), R works like START: till, then plant
        if ((down & KEY_R) && hand == 1 && (h.block == GRASS || h.block == DIRT || h.block == FARMLAND)) {
            down &= ~KEY_R;
            held &= ~KEY_R;
            if (h.block == FARMLAND && !creative && !seeds && !veg[0] && !veg[1] && !veg[2] && !veg[3] && seedPick != SWEET_PICK &&
                !sweetPlotAt(h.cell[0], h.cell[1] + 1, h.cell[2]))
                strcpy(msg, "No seeds. Break grass to find some");
            else down |= KEY_START;
        }
        if ((down & (KEY_R | KEY_START)) && hand == SWEET_HAND && (h.block == GRASS || h.block == DIRT) && !inNether &&
            h.cell[1] + 1 < H && !get(h.cell[0], h.cell[1] + 1, h.cell[2])) {
            map[h.cell[0]][h.cell[1]][h.cell[2]] = FARMLAND;
            dirty = true;
            sweetUse(h.cell, SWEET_PICK, creative, msg, sizeof(msg));
            down &= ~(KEY_R | KEY_START);
            held &= ~(KEY_R | KEY_START);
        }
        if ((down & KEY_R) && hand == SWEET_HAND && h.block == FARMLAND && !inNether) {
            sweetUse(h.cell, SWEET_PICK, creative, msg, sizeof(msg));
            down &= ~KEY_R;
            held &= ~KEY_R;
        }
        auto pickCrop = [&]() { // h is a crop
            playSfx(SFX_BREAK);
            bool ripe = off[h.cell[0]][h.cell[1]][h.cell[2]] >= RIPE;
            int kind = h.block - CROP;
            if (!creative) {
                const int count = !ripe ? 1 : h.block == CROP || h.block == CABBAGE ? 2 : 3;
                dropItems(h.cell[0], h.cell[1], h.cell[2], stock[kind], D_SEEDS + (kind ? kind + 1 : 0), count);
                if (ripe && h.block == CROP) dropItems(h.cell[0], h.cell[1], h.cell[2], &wheat, D_WHEAT, 1);
            }
            if (ripe) earn(ACH_HARVEST);
            if (ripe) snprintf(msg, sizeof(msg), "Harvested %s!", names[h.block]);
            else strcpy(msg, "Picked too early");
            map[h.cell[0]][h.cell[1]][h.cell[2]] = AIR;
            off[h.cell[0]][h.cell[1]][h.cell[2]] = 0;
            dirty = true;
        };
        if ((down & KEY_L) && isCrop(h.block) && aimedMob(eye, aim, h.dist) < 0) {
            pickCrop();
            down &= ~KEY_L;
            held &= ~KEY_L;
        }
        // shears: R on a sheep gives wool, and it grows back
        if ((down & KEY_R) && hand == SHEARS_HAND) {
            const int a = aimedMob(eye, aim, h.block && h.dist < 4 ? h.dist : 4);
            if (a >= 0 && mobs[a].type == SHEEP && mobs[a].baby <= 0) {
                if (mobs[a].spit > 0) strcpy(msg, "Its wool is still growing back");
                else {
                    mobs[a].spit = 60;
                    const int woolOf[4] = {0, 4, 6, 14}; // white, red, yellow, pink
                    have[NEWBLOCK + 16 + woolOf[mobs[a].job]] += 1 + rand() % 3;
                    strcpy(msg, "You got wool");
                    playSfx(SFX_CRAFT);
                }
            } else strcpy(msg, "Aim at a sheep");
            down &= ~KEY_R;
            held &= ~KEY_R;
        }
        // dyes: hold a rose, daisy or bloom and press R on a sheep
        if ((down & KEY_R) && hand < 0 && (pick == ROSE || pick == DAISY || pick == BLOOM)) {
            const int a = aimedMob(eye, aim, h.block && h.dist < 4 ? h.dist : 4);
            if (a >= 0 && mobs[a].type == SHEEP) {
                const int color = pick == ROSE ? 1 : pick == DAISY ? 2 : 3;
                if (mobs[a].job == color) strcpy(msg, "It's already that color");
                else if (!creative && have[pick] <= 0) strcpy(msg, "You're out of that flower");
                else {
                    mobs[a].job = color;
                    if (!creative) have[pick]--;
                    strcpy(msg, "You dyed the sheep!");
                    playSfx(SFX_CRAFT);
                }
                down &= ~KEY_R;
                held &= ~KEY_R;
            }
        }
        // fishing: is there water where you're looking, before any solid block?
        bool atWater = false;
        for (float d = 0.2f; d < (h.block ? h.dist : 5) && !atWater; d += 0.2f)
            atWater = get((int)floorf(eye[0] + aim[0] * d), (int)floorf(eye[1] + aim[1] * d), (int)floorf(eye[2] + aim[2] * d)) == WATER;
        if (fishing && (side || fwd || sitting)) { fishing = false; strcpy(msg, "You stopped fishing"); }
        if (fishing) {
            if (now > biteAt + 1500) { fishing = false; strcpy(msg, "It got away..."); }
            else if (now >= biteAt && now - (u64)(dt * 1000) < biteAt) { strcpy(msg, "! ! ! Press START ! ! !"); playSfx(SFX_COIN); }
        }
        if ((down & KEY_R) && hand == ROD_HAND) { // R casts the rod and reels it in
            if (fishing || atWater) down |= KEY_START;
            else strcpy(msg, "Aim at water");
            down &= ~KEY_R;
            held &= ~KEY_R;
        }
        if (down & KEY_START) { // use what you're looking at, otherwise eat
            if (sitting) sitting = false;
            else if (fishing) {
                fishing = false;
                if (now >= biteAt) { fish++; dropXp(p[0] + sinf(yaw), p[1] + 1.5f, p[2] + cosf(yaw), 1 + rand() % 6); snprintf(msg, sizeof(msg), "Caught a fish! (%d)", fish); playSfx(SFX_CRAFT); }
                else strcpy(msg, "Too early!");
            } else if (!inNether && !inEnd && aimedBell(eye, aim)) {
                ringBell();
                strcpy(msg, "Ding! Villagers, go home!");
            } else if (atWater && !side && !fwd) {
                fishing = true;
                biteAt = now + 2000 + rand() % 4000;
                strcpy(msg, "Fishing... wait for the !");
                playSfx(SFX_PLACE);
            }
            else if (int v = aimedMob(eye, aim, h.block && h.dist < 4 ? h.dist : 4); v >= 0 && isVillager(mobs[v].type)) {
                int flint = gear[0] >> 16 & 1;
                const Trade farm[6] = {{"wheat", &wheat, 6, "emerald", nullptr, 1}, {"carrots", &veg[0], 8, "emerald", nullptr, 1},
                                       {"potatoes", &veg[1], 8, "emerald", nullptr, 1}, {"tomatoes", &veg[2], 6, "emerald", nullptr, 1},
                                       {"emerald", nullptr, 1, "wheat seeds", &seeds, 8}, {"emerald", nullptr, 1, "flint and steel", &flint, 1}};
                const Trade shop[6] = {{"fish", &fish, 4, "emerald", nullptr, 1}, {"apples", &apples, 8, "emerald", nullptr, 1},
                                       {"cabbages", &veg[3], 5, "emerald", nullptr, 1}, {"emerald", nullptr, 1, "bread", &bread, 4},
                                       {"emerald", nullptr, 1, "cooked fish", &cookedFish, 3},
                                       {"emerald", nullptr, 1, "obsidian", &have[OBSIDIAN], 10}};
                bool farmer = mobs[v].type == FARMER;
                const Trade magic[3] = {{"wheat", &wheat, 10, "emerald", nullptr, 2}, {"emerald", nullptr, 2, "obsidian", &have[OBSIDIAN], 24},
                                        {"emerald", nullptr, 3, "cooked fish", &cookedFish, 12}};
                const Trade catches[2] = {{"emerald", nullptr, 1, "fish", &fish, 2, &fishBasket},
                                          {"emerald", nullptr, 2, "cooked fish", &cookedFish, 3, &fishBasket}};
                const int job = mobs[v].job;
                if (mobs[v].baby > 0) strcpy(msg, "Babies can't trade yet");
                else if (job == 2) strcpy(msg, "Hmm! (just a villager)");
                else if (job == 1) openTrade("Enchanter", magic, 3, top, bottom);
                else if (job == 3) openTrade("Fisherman", catches, 2, top, bottom);
                else if (job == 4) talkBuilder(p, yaw, msg, sizeof(msg), top, bottom);
                else openTrade(farmer ? "Farmer" : "Peddler", farmer ? farm : shop, 6, top, bottom);
                if (flint) gear[0] |= 1 << 16; saveOres(); // emeralds you traded
                last = osGetTime();
            }
            else if (h.block == TNT) { // light it with flint and steel
                bool already = false;
                for (int i = 0; i < fusedN; i++) already = already || (fused[i].x == h.cell[0] && fused[i].y == h.cell[1] && fused[i].z == h.cell[2]);
                if (!creative && !(gear[0] >> 16 & 1)) strcpy(msg, "Buy flint and steel from the Farmer");
                else if (!already && fusedN < 16) {
                    fused[fusedN++] = {h.cell[0], h.cell[1], h.cell[2], 3};
                    playSfx(SFX_FIRE);
                    strcpy(msg, "TNT lit! Run!");
                }
            }
            else if (h.block == OBSIDIAN) {
                if (!creative && !(gear[0] >> 16 & 1)) strcpy(msg, "Buy flint and steel from the Farmer");
                else if (lightPortal(h.cell[0], h.cell[1], h.cell[2])) {
                    dirty = true;
                    playSfx(SFX_CRAFT);
                    strcpy(msg, "The portal is lit! Walk in");
                } else strcpy(msg, "Frame needs a 2 wide, 3 tall hole");
            }
            else if (isSeat(h.block)) {
                if (isCube(get(h.cell[0], h.cell[1] + 1, h.cell[2]))) strcpy(msg, "No room to sit there");
                else if (!creative && !swim && !blocked(p[0], p[1] - 0.1f, p[2])) strcpy(msg, "Land first, then sit");
                else {
                    sitting = true;
                    memcpy(seat, h.cell, sizeof(seat));
                    seatType = h.block;
                    seatYaw = yaw = facing(seat[0], seat[1], seat[2]) * 1.5708f;
                    pitch = -0.15f;
                    strcpy(msg, "Comfy! START to stand up");
                }
            } else if (isDoor(h.block)) {
                int x = h.cell[0], y = h.cell[1], z = h.cell[2];
                if (isDoor(get(x, y - 1, z))) y--; // lower half
                unsigned char open = !off[x][y][z];
                off[x][y][z] = off[x][y + 1][z] = open;
                if (!open && blocked(p[0], p[1], p[2])) off[x][y][z] = off[x][y + 1][z] = 1; // you are in the doorway
                dirty = true;
                playSfx(SFX_PLACE);
            } else if (h.block == CHEST) {
                if (!inNether && !inEnd && openHunt(h.cell, seed, p, msg, sizeof(msg))) dirty = true;
                openChest(chestKey(h.cell), itemNames, bag, items, top, bottom);
                last = osGetTime();
            } else if (isSwitch(h.block)) {
                unsigned char &o = off[h.cell[0]][h.cell[1]][h.cell[2]];
                o = !o;
                dirty = true;
                strcpy(msg, o ? "Switched off" : "Switched on");
            } else if (h.block == TORCH && isCamp(h.cell[0], h.cell[1], h.cell[2])) {
                if (creative) strcpy(msg, "The campfire crackles");
                else if (fish) { fish--; cookedFish++; strcpy(msg, "You cooked a fish!"); playSfx(SFX_FIRE); }
                else strcpy(msg, "Bring a fish to cook");
            } else if (h.block == STOVE) {
                if (sweetCook(msg, sizeof(msg))) {}
                else if (creative) strcpy(msg, "Something smells delicious!");
                else if (fish) { fish--; cookedFish++; strcpy(msg, "You cooked a fish!"); }
                else if (apples) { apples--; baked++; strcpy(msg, "You baked an apple!"); }
                else if (veg[1]) { veg[1]--; bakedPotato++; strcpy(msg, "You baked a potato!"); }
                else strcpy(msg, "Bring a fish, apple or potato");
            } else if (isCrop(h.block)) {
                int grown = off[h.cell[0]][h.cell[1]][h.cell[2]];
                if (grown >= RIPE) pickCrop();
                else snprintf(msg, sizeof(msg), "%s: %d%% grown", names[h.block], grown * 100 / RIPE);
            } else if ((h.block == GRASS || h.block == DIRT) && (hoe || creative) && h.cell[1] + 1 < H && !get(h.cell[0], h.cell[1] + 1, h.cell[2])) {
                map[h.cell[0]][h.cell[1]][h.cell[2]] = FARMLAND;
                dirty = true;
                strcpy(msg, "Tilled the soil");
            } else if (h.block == FARMLAND && (creative || seeds || veg[0] || veg[1] || veg[2] || veg[3]) && h.cell[1] + 1 < H && !get(h.cell[0], h.cell[1] + 1, h.cell[2])) {
                while (!creative && !*stock[seedPick]) seedPick = (seedPick + 1) % 5; // ran out: use the next kind
                map[h.cell[0]][h.cell[1] + 1][h.cell[2]] = CROP + seedPick;
                off[h.cell[0]][h.cell[1] + 1][h.cell[2]] = 0;
                if (!creative) (*stock[seedPick])--;
                dirty = true;
                snprintf(msg, sizeof(msg), "Planted %s", names[CROP + seedPick]);
            } else if (!creative && hunger < 20) {
                int food = 0;
                if (cookedFish) { cookedFish--; food = 8; }
                else if (bread) { bread--; food = 5; }
                else if (bakedPotato) { bakedPotato--; food = 8; }
                else if (baked) { baked--; food = 8; }
                else if (apples) { apples--; food = 4; }
                else if (veg[3] > 1) { veg[3]--; food = 4; }
                else if (veg[2] > 1) { veg[2]--; food = 3; }
                else if (veg[0] > 1) { veg[0]--; food = 3; }
                hunger = hunger + food > 20 ? 20 : hunger + food;
                if (food) playSfx(SFX_EAT);
            }
        }
        // mining: hold L on a block until it cracks (creative still breaks at once)
        if (!(held & KEY_L)) mineArmed = false;
        else if (down & KEY_L) mineArmed = true;
        bool mined = false;
        {
            const int up = h.block ? get(h.cell[0], h.cell[1] + 1, h.cell[2]) : AIR;
            Note *framed = h.block == RUG && decoAt(h.cell[0], h.cell[1], h.cell[2]) == FRAME ? noteAt(h.cell[0], h.cell[1], h.cell[2]) : nullptr;
            const bool can = !sitting && h.block && h.cell[1] > 0 && h.block != PORTAL && !isCrop(h.block) && !(framed && framed->item) &&
                             !(h.block == CHEST && findChest(chestKey(h.cell))) && !(!isDoor(h.block) && (isDoor(up) || up == CHEST));
            if (creative) mined = can && (down & KEY_L);
            else if (can && mineArmed) {
                if (memcmp(mineCell, h.cell, sizeof(mineCell))) { // a new block: start over
                    memcpy(mineCell, h.cell, sizeof(mineCell));
                    mineTime = mineTick = 0;
                }
                for (int k = 0; k < 3; k++) mineN[k] = h.prev[k] - h.cell[k];
                const int b = h.block;
                mineNeed = !isCube(b) || b == LEAF || b == GLASS || isStained(b) ? 0.35f
                         : b == GRASS || b == DIRT || b == SAND || b == FARMLAND ? 0.7f
                         : b == STONE ? (pickaxe ? 0.8f : 1.6f)
                         : b == OBSIDIAN ? 3.0f : 1.1f;
                if (pickaxe && (b == STONE || b == NEWBLOCK || b == OBSIDIAN)) mineNeed /= mineSpeed(gear[1]); // NEWBLOCK = cobblestone
                mineTime += dt;
                mineTick += dt;
                swing = 1 - fmodf(mineTime * 3.5f, 1.0f); // the arm keeps swinging
                if (hand < 0 && !gunReady && !katanaReady && punchCatOn()) {
                    if (punchTime <= 0) punchStart = now;
                    punchTime = 0.5f;
                }
                if (mineTick > 0.28f) { mineTick = 0; playStep(stepSound(b)); if (b == AMETHYST) playSfx(SFX_CHIME); }
                if (mineTime >= mineNeed) { mined = true; mineTime = 0; mineCell[1] = -1; }
            } else { mineTime = 0; mineCell[1] = -1; }
        }
        if (h.block == AMETHYST && (down & KEY_L)) playSfx(SFX_CHIME);
        if (h.block == TV && (down & KEY_ZR)) { // next GIF. turns the TV on if it was off
            unsigned char &o = off[h.cell[0]][h.cell[1]][h.cell[2]];
            if (o) o = 0, dirty = true;
            else tvNext();
            snprintf(msg, sizeof(msg), "TV channel %d of %d", tvNow + 1, TVCHANNELS);
        }
        if (mined) burstMine(h.cell, rgb[h.block == GRASS ? DIRT : h.block]);

        if (sitting) {
            // no breaking or placing from a seat
        } else if (decoAt(h.cell[0], h.cell[1], h.cell[2]) == SIGN && h.block == RUG && (down & KEY_R)) { // change the words
            Note *o = noteAt(h.cell[0], h.cell[1], h.cell[2]);
            if (o && askText("Write on your sign", o->text, sizeof(o->text))) dirty = true, saveDeco(seed);
            last = osGetTime();
        } else if (h.block == RUG && decoAt(h.cell[0], h.cell[1], h.cell[2]) == FRAME && (down & (KEY_R | KEY_L)) &&
                   noteAt(h.cell[0], h.cell[1], h.cell[2]) && ((down & KEY_R) || noteAt(h.cell[0], h.cell[1], h.cell[2])->item)) {
            Note &o = *noteAt(h.cell[0], h.cell[1], h.cell[2]);
            if (down & KEY_L) { // take the block back out
                if (!creative) have[o.item]++;
                frameFill(o, 0);
                dirty = true;
            } else if (o.item) strcpy(msg, "L takes it out");
            else if (hand < 0 && isCube(pick) && (creative || have[pick])) {
                if (!creative) have[pick]--;
                frameFill(o, pick);
                dirty = true;
            } else strcpy(msg, "Hold a full block to frame it");
            saveDeco(seed);
        } else if (h.block == RUG && decoAt(h.cell[0], h.cell[1], h.cell[2]) == ANVIL && (down & KEY_R)) { // name a tag
            if (!tagName[0] && !decoStock[NAMETAG]) strcpy(msg, "Craft a name tag first");
            else {
                const bool fresh = !tagName[0];
                if (askText("Name for your wolf", tagName, sizeof(tagName))) {
                    if (fresh) decoStock[NAMETAG]--;
                    strcpy(msg, "Now press A on your wolf");
                    saveDeco(seed);
                }
                last = osGetTime();
            }
        } else if (decoMode && h.block && h.block != BED && (down & KEY_R)) { // place it
            if (inNether) strcpy(msg, "Not in the Nether");
            else if (placeDeco(h.prev, h.cell, yaw)) {
                if (decoMode >= STAIRS && blocked(p[0], p[1], p[2])) { // not inside yourself
                    takeDeco(h.prev[0], h.prev[1], h.prev[2], false, have);
                    map[h.prev[0]][h.prev[1]][h.prev[2]] = AIR;
                } else if (decoMode >= SAPLING) playSfx(SFX_PLACE);
                dirty = true;
                if (decoMode == SIGN) {
                    Note *o = noteAt(h.prev[0], h.prev[1], h.prev[2]);
                    if (o) askText("Write on your sign", o->text, sizeof(o->text));
                    last = osGetTime();
                }
                saveDeco(seed);
            } else strcpy(msg, !decoStock[decoMode] ? "None left" : decoMode == FRAME || decoMode == LADDER ? "Aim at the side of a block"
                                : decoMode == SAPLING ? "Plant it on grass or dirt" : decoMode == FLOWERBOX ? "Aim at the side of a block" : decoMode == WINDCHIME ? "Hang it under a block" : decoMode >= WINDCHIME ? "Aim at the top of a block" : decoMode >= STAIRS ? "No room here" : "Aim at the top of a block");
        } else if (railMode && h.block && h.block != BED && (down & KEY_R)) { // lay a rail
            if (inNether) strcpy(msg, "No rails in the Nether");
            else if (layRail(h.prev, yaw)) {
                dirty = true;
                saveRails(seed);
                snprintf(msg, sizeof(msg), "Rails left: %d", railStock[railMode - 1]);
            } else strcpy(msg, railStock[railMode - 1] ? "Aim at the top of a block" : "No rails left");
        } else if (h.block == BED && (down & KEY_R)) { // sleep, the Minecraft way
            if (inNether || inEnd) { // beds blow up outside the Overworld
                removeBed(h.cell[0], h.cell[1], h.cell[2]);
                dirty = true;
                if (!creative) health -= 14, redFlash = 1, cause = "Your bed exploded";
                strcpy(msg, "BOOM! Don't sleep here");
                playSfx(SFX_HURT);
            } else {
                setBed(h.cell, p); // using a bed sets your respawn point, even by day
                saveRails(seed);
                bool monsters = false;
                for (const Mob &m : mobs)
                    monsters = monsters || (m.alive && hostile(m.type) && fabsf(m.x - h.cell[0] - 0.5f) < 8 &&
                                            fabsf(m.y - h.cell[1]) < 5 && fabsf(m.z - h.cell[2] - 0.5f) < 8);
                const bool night = sinf(dayTime / DAY * 6.2832f) < 0;
                if (!night && weather != 2) strcpy(msg, "Respawn set. Sleep only at night");
                else if (monsters) strcpy(msg, "You may not rest: monsters nearby");
                else {
                    dayTime = DAY * 0.05f;
                    weather = 0;
                    weatherTime = 90;
                    strcpy(msg, "Good morning!");
                }
            }
        } else if (isCrop(h.block) && (down & KEY_L)) {
            pickCrop();
        } else if (h.block == CHEST && (down & KEY_L) && findChest(chestKey(h.cell))) {
            strcpy(msg, "Empty the chest first");
        } else if (h.block && !isDoor(h.block) && (down & KEY_L) &&
                   (isDoor(get(h.cell[0], h.cell[1] + 1, h.cell[2])) || get(h.cell[0], h.cell[1] + 1, h.cell[2]) == CHEST)) {
            strcpy(msg, "Break what's on top first");
        } else if (h.block == PORTAL && (down & KEY_L)) {
            breakPortal(h.cell[0], h.cell[1], h.cell[2]);
            dirty = true;
        } else if (mined) {
            if (h.block == OBSIDIAN) breakPortal(h.cell[0], h.cell[1], h.cell[2]);
            if (h.block == BED && off[h.cell[0]][h.cell[1]][h.cell[2]]) {
                const int o = off[h.cell[0]][h.cell[1]][h.cell[2]];
                removeBed(h.cell[0], h.cell[1], h.cell[2]);
                map[h.cell[0]][h.cell[1]][h.cell[2]] = BED; // put this half back so it is collected as one bed
                off[h.cell[0]][h.cell[1]][h.cell[2]] = o;
                dirty = true;
            }
            if (isDoor(h.block)) { // remove the other half too
                int other = isDoor(get(h.cell[0], h.cell[1] - 1, h.cell[2])) ? h.cell[1] - 1 : h.cell[1] + 1;
                map[h.cell[0]][other][h.cell[2]] = AIR;
                off[h.cell[0]][other][h.cell[2]] = 0;
            }
            const int ore = oreAt(h.cell[0], h.cell[1], h.cell[2]);
            const int station = stationAt(h.cell[0], h.cell[1], h.cell[2]);
            if (station == CRAFT_TABLE) have[PLANK] += 4; // you get back what it cost
            if (station == FURNACE) have[STONE] += 8;
            if (station == BREW_STAND) have[STONE] += 3, have[GLASS] += 1;
            if (station == ENCHANT_TABLE) {
                have[OBSIDIAN] += 4;
                if (!creative) gems.diamonds += 2, saveGems();
            }
            const bool rail = takeRail(h.cell[0], h.cell[1], h.cell[2], creative);
            const bool deco = takeDeco(h.cell[0], h.cell[1], h.cell[2], creative, have);
            if (deco) saveDeco(seed);
            if (!rail && !deco && !ore && !station && (creative || h.block != STONE || pickaxe)) {
                const int got = h.block == FARMLAND ? DIRT : h.block;
                if (creative) have[got]++;
                else dropItems(h.cell[0], h.cell[1], h.cell[2], &have[got], D_BLOCK + got, 1); // pops out, then flies to you
            }
            if (!creative && h.block == GRASS && ++grassBroken % 2 == 0) { // every 2nd grass block, a different kind each time
                int kind = (grassBroken / 2 - 1) % 5;
                (*stock[kind])++;
                snprintf(msg, sizeof(msg), "Found: %s", kind ? names[CROP + kind] : "Wheat seeds");
            }
            else if (!creative && h.block == STONE && !pickaxe) strcpy(msg, "Craft a pickaxe to collect stone");
            const bool strong = ore && pickaxe && upGet(gear[1], PICK_TIER) >= oreTier(ore);
            if (!creative && ore && !strong)
                strcpy(msg, !pickaxe ? "Craft a pickaxe to mine ores" : oreTier(ore) == 1 ? "Needs a stone pickaxe or better" : "Needs an iron pickaxe or better");
            if (!creative && strong) { // what each ore gives, like Minecraft
                const char *got = "";
                if (ore == COAL_ORE) have[TORCH] += 4, got = "Coal! +4 torches";
                else if (ore == IRON_ORE) mineral[RAWIRON]++, got = "Raw iron! Smelt it in a furnace";
                else if (ore == GOLD_ORE) mineral[RAWGOLD]++, got = "Raw gold! Smelt it in a furnace";
                else if (ore == REDSTONE_ORE) have[LANTERN]++, got = "Redstone! +1 lantern";
                else if (ore == LAPIS_ORE) have[NEWBLOCK + 15]++, got = "Found a lapis block!";
                else if (ore == EMERALD_ORE) mineral[EMERALD]++, got = "Found an emerald!";
                else gems.diamonds++, saveGems(), got = "Found a diamond!";
                saveOres();
                playSfx(SFX_COIN);
                strcpy(msg, got);
                if (ore != IRON_ORE && ore != GOLD_ORE) // like Minecraft, those two give XP only when smelted
                    dropXp(h.cell[0] + 0.5f, h.cell[1] + 0.5f, h.cell[2] + 0.5f, ore == COAL_ORE ? 2 : ore == REDSTONE_ORE || ore == LAPIS_ORE ? 4 : 6);
            }
            if (!creative && h.block == LEAF && ++leaves % 5 == 0) apples++; // every 5th leaf
            if (!creative && h.block == LEAF && leaves % 4 == 0) { // and every 4th one a sapling
                decoStock[SAPLING]++;
                strcpy(msg, "Found a sapling!");
            }
            map[h.cell[0]][h.cell[1]][h.cell[2]] = isWet(h.block) ? WATER : AIR;
            off[h.cell[0]][h.cell[1]][h.cell[2]] = 0;
            if (skyKind == 1 && !inNether && h.cell[0] == W / 2 && h.cell[1] == 10 && h.cell[2] == D / 2)
                map[W / 2][10][D / 2] = oneBlockNext(seed); // the one block comes back
            playSfx(h.block == AMETHYST ? SFX_AMETBREAK : SFX_BREAK);
            takeRail(h.cell[0], h.cell[1] + 1, h.cell[2], creative);
            const int over = rugMark(h.cell[0], h.cell[1] + 1, h.cell[2]);
            const bool stays = isLadder(over) || isStair(over) || (over >= BOXOFF && over < BOXOFF + 4) || (over >= PANEOFF && over < AWNOFF + 4) || (over >= CHIMEOFF && over < CHIMEOFF + 4);
            if (!stays && takeDeco(h.cell[0], h.cell[1] + 1, h.cell[2], creative, have)) saveDeco(seed);
            if (rail) saveRails(seed);
            if (!stays && h.cell[1] + 1 < H && map[h.cell[0]][h.cell[1] + 1][h.cell[2]] && !isCube(map[h.cell[0]][h.cell[1] + 1][h.cell[2]]) &&
                map[h.cell[0]][h.cell[1] + 1][h.cell[2]] != WATER)
                map[h.cell[0]][h.cell[1] + 1][h.cell[2]] = isWet(map[h.cell[0]][h.cell[1] + 1][h.cell[2]]) ? WATER : AIR;
            dirty = true;
        } else if (hand == CAKE_HAND && h.block && (down & KEY_R)) { // set the cake down
            const int x = h.prev[0], y = h.prev[1], z = h.prev[2];
            if (!inNether && !inEnd && isCube(h.block) && x == h.cell[0] && z == h.cell[2] && y == h.cell[1] + 1 && y < H && !map[x][y][z]) {
                map[x][y][z] = RUG;
                off[x][y][z] = CAKEOFF;
                if (!creative) gear[2 + CAKE_HAND - TREAT]--;
                playSfx(SFX_PLACE);
                dirty = true;
                strcpy(msg, "R to eat a slice");
            } else strcpy(msg, inNether || inEnd ? "Cake only in the Overworld" : "Aim at the top of a block");
        } else if (hand == ROCKET_HAND && gliding && (down & KEY_R)) { // rocket push
            boost = 2.0f;
            playSfx(SFX_FIREWORK);
        } else if (hand == ROCKET_HAND && (down & KEY_R)) { // launch from where you point, or just ahead of you
            const float x = h.block ? h.prev[0] + 0.5f : eye[0] + sinf(yaw) * 4, y = h.block ? h.prev[1] + 0.5f : eye[1] - 1,
                        z = h.block ? h.prev[2] + 0.5f : eye[2] + cosf(yaw) * 4;
            launchFirework(x, y, z);
        } else if (hand >= 0 && (down & KEY_R)) { // tools and food can't be placed
        } else if (h.block && pick == BED && (down & KEY_R) && h.prev[1] < H && (creative || have[pick])) {
            // the foot goes where you aim and the head goes away from you
            const int x = h.prev[0], y = h.prev[1], z = h.prev[2], d = (int)lroundf(yaw / 1.5708f) & 3,
                      hx = x + bedDx[d], hz = z + bedDz[d];
            if (bedRoom(x, y, z) && bedRoom(hx, y, hz)) {
                map[x][y][z] = map[hx][y][hz] = BED;
                off[x][y][z] = 1 + d;
                off[hx][y][hz] = 5 + d;
                if (blocked(p[0], p[1], p[2])) removeBed(x, y, z); // not inside yourself
                else {
                    if (!creative) have[pick]--;
                    dirty = true;
                    playSfx(SFX_PLACE);
                }
            } else strcpy(msg, "A bed needs two free blocks of floor");
        } else if (h.block && (down & KEY_R) && h.prev[1] < H && (creative || have[pick]) &&
                   (isCube(pick) || pick == WATER ||
                    (isCoral(pick) ? get(h.prev[0], h.prev[1], h.prev[2]) == WATER && solidAt(h.prev[0], h.prev[1] - 1, h.prev[2]) :
                    (get(h.prev[0], h.prev[1], h.prev[2]) != WATER && supported(pick, h.prev[0], h.prev[1], h.prev[2]))))) {
            Block &b = map[h.prev[0]][h.prev[1]][h.prev[2]];
            Block old = b;
            b = pick;
            off[h.prev[0]][h.prev[1]][h.prev[2]] = pick == STONE; // 1 = placed by you: no diamond
            dirty = true;
            Block *above = isDoor(pick) ? &map[h.prev[0]][h.prev[1] + 1][h.prev[2]] : nullptr;
            if (above) { *above = pick; off[h.prev[0]][h.prev[1] + 1][h.prev[2]] = 0; }
            if (blocked(p[0], p[1], p[2])) { b = old; if (above) *above = AIR; } // not inside yourself
            else if (!creative) have[pick]--;
            if (b != old) playSfx(pick == AMETHYST ? SFX_AMETPLACE : SFX_PLACE);
        }

        // weather changes every minute or two; after rain or a storm it turns sunny again
        if (inNether) { weather = 0; weatherTime = 90; gloom = flash = thunderTime = 0; }
        weatherTime -= dt;
        if (weatherTime <= 0) {
            weather = weather ? 0 : rand() % 3 ? 1 : 2;
            weatherTime = weather ? 45 + rand() % 46 : 90 + rand() % 91;
            strcpy(msg, weather == 0 ? "The sun is out!" : weather == 1 ? "It's starting to rain" : "A storm is coming!");
        }
        float want = weather == 0 ? 0 : weather == 1 ? 0.6f : 1;
        gloom += want > gloom ? fminf(want - gloom, dt * 0.3f) : -fminf(gloom - want, dt * 0.3f);
        setRain(weather);
        flash = flash > dt * 4 ? flash - dt * 4 : 0;
        if (weather == 2 && (boltTime -= dt) <= 0) { // lightning first, thunder a moment later
            flash = 1;
            thunderTime = 0.4f + (rand() % 100) / 100.0f;
            boltTime = 5 + rand() % 9;
        }
        if (thunderTime > 0 && (thunderTime -= dt) <= 0) playSfx(SFX_THUNDER);

        growTime += dt;
        if (growTime >= 1) { // once a second; water within 4 blocks doubles the speed
            growTime -= 1;
            for (int x = 0; x < W; x++)
            for (int y = 1; y < H; y++)
            for (int z = 0; z < D; z++) {
                if (map[x][y][z] == RUG && isSapling(off[x][y][z]) && rand() % 20 == 0 && !(abs((int)floorf(p[0]) - x) <= 1 && abs((int)floorf(p[2]) - z) <= 1))
                    dirty = growSapling(x, y, z) || dirty; // never while you stand next to it
                if (!isCrop(map[x][y][z]) || off[x][y][z] >= RIPE) continue;
                bool wet = false;
                if (weather) { // rain waters crops under the open sky
                    wet = true;
                    for (int up = y + 1; up < H; up++)
                        if (map[x][up][z]) wet = false;
                }
                for (int dx = -4; dx <= 4; dx++)
                    for (int dz = -4; dz <= 4; dz++)
                        if (get(x + dx, y - 1, z + dz) == WATER) wet = true;
                int before = off[x][y][z] * 3 / RIPE;
                int after = off[x][y][z] + (wet ? 2 : 1);
                off[x][y][z] = after > RIPE ? RIPE : after;
                if (off[x][y][z] * 3 / RIPE != before) dirty = true;
            }
        }

        // third person: the camera leaves your head, but you still aim from it
        float bodyYaw = boat.riding ? boat.yaw : sitting ? seatYaw : yaw, camYaw = yaw;
        float body[3] = {sitting ? eye[0] : p[0], sitting ? seat[1] - 0.17f : p[1], sitting ? eye[2] : p[2]};
        const int realView = viewMode; // as a cat you see yourself, then it goes back
        const bool asCat = punchTime > 0;
        if (viewMode) {
            // view 2 looks back at your face
            if (viewMode == 2) { camYaw += 3.1416f; sps = -sps; }
            sy = sinf(camYaw); cy = cosf(camYaw);
            float back[3] = {-sy * cps, -sps, -cy * cps}, far = 0.2f;
            while (far < 4) { // stop before going into a wall
                float t = far + 0.3f;
                if (isCube(get((int)floorf(eye[0] + back[0] * t), (int)floorf(eye[1] + back[1] * t), (int)floorf(eye[2] + back[2] * t)))) break;
                far += 0.1f;
            }
            for (int i = 0; i < 3; i++) eye[i] += back[i] * far;
        }

        if (!framesReady) framesReady = true, loadFrames(), dirty = true;
        C3D_FrameBegin(C3D_FRAME_SYNCDRAW);
        if (frames < 3 && ++frames == 3) noteStart(0); // two whole frames were drawn: it works
        dayTime = fmodf(dayTime + dt, DAY);
        if (!inNether) {
            keepVillagers(p);
            villagerChatter(dt, p);
            villageBell(dt, dirty);
            villageWalk(dt);
            villagerRoutine(dt, sinf(dayTime / DAY * 6.2832f) < 0 || weather != 0 || bellTime > 0, dirty);
            villagerWork(dt, sinf(dayTime / DAY * 6.2832f) < 0 || weather != 0 || bellTime > 0, p, dirty, msg, sizeof(msg));
            builderWork(dt, p, dirty, msg, sizeof(msg));
        }
        if (fancyWater && (now / 100) != ((now - (u64)(dt * 1000)) / 100)) animateWater(&tex, waterTime);
        float angle = dayTime / DAY * 6.2832f, sunH = sinf(angle);
        float day = 0.5f + sunH * 2; // 0 = night, 1 = day, between = dawn and dusk
        day = day < 0 ? 0 : day > 1 ? 1 : day;
        float dusk = 1 - fabsf(sunH) * 2.5f; // sunrise and sunset glow
        if (dusk < 0) dusk = 0;
        auto blend = [&](int nr, int ng, int nb, int dr, int dg, int db, int gr, int gg, int gb) {
            float r = nr + (dr - nr) * day, g = ng + (dg - ng) * day, b = nb + (db - nb) * day;
            return C2D_Color32((int)(r + (gr - r) * dusk), (int)(g + (gg - g) * dusk), (int)(b + (gb - b) * dusk), 255);
        };
        // deep blue by day, teal over orange at sunset
        u32 high = blend(12, 18, 44, 62, 104, 160, 40, 66, 104);
        u32 mid = blend(24, 34, 68, 112, 158, 204, 118, 146, 150);
        u32 low = blend(40, 46, 80, 196, 214, 228, 248, 150, 62);
        static Shader aeroNow; // its sky turns purple, pink and gold at sunset
        if (shaderNow() == AERO && fx) {
            aeroNow = shaderPacks[2];
            const int eve[6] = {104, 118, 208, 244, 182, 196};
            for (int i = 0; i < 6; i++) aeroNow.v[3 + i] += (int)((eve[i] - aeroNow.v[3 + i]) * dusk);
            fx = &aeroNow;
        }
        if (fx) { // blend the sky toward the shader's colors, darker at night
            auto mixSky = [&](u32 c, int at) {
                float k = 0.25f + 0.75f * day;
                int out[3];
                for (int i = 0; i < 3; i++)
                    out[i] = (int)(((c >> (8 * i)) & 255) * 0.3f + fx->v[at + i] * k * 0.7f);
                return C2D_Color32(out[0], out[1], out[2], 255);
            };
            high = mixSky(high, 3);
            low = mixSky(low, 6);
            mid = blend(24, 34, 68, 112, 158, 204, 118, 146, 150);
        }
        Dream dream = dreamNow(angle, safeLevel < 5 ? gloom : 1);
        if (safeLevel >= 5) { dream.all = 0; for (float &w : dream.w) w = 0; }
        high = dreamColor(dream, high, 0);
        mid = dreamColor(dream, mid, 1);
        low = dreamColor(dream, low, 2);
        for (int i = 0; i < 3; i++) cloudTint[i] = DREAM(dream, 255, cloud[i]);
        cloudTint[3] = dream.all * 0.85f;
        cloudSize = 1 + 0.6f * dream.w[3];
        DreamCam cam = {sy, cy, sps, cps};
        auto cloudy = [&](u32 c) { // grey the sky when the weather turns
            const int grey[3] = {96, 104, 122};
            int out[3];
            for (int i = 0; i < 3; i++) {
                int was = (c >> (8 * i)) & 255;
                out[i] = (int)(was + (grey[i] * (0.25f + 0.75f * day) - was) * gloom);
            }
            return C2D_Color32(out[0], out[1], out[2], 255);
        };
        high = cloudy(high);
        low = cloudy(low);
        mid = cloudy(mid);
        if (inNether) { // dark red haze instead of a sky
            high = C2D_Color32(40, 6, 8, 255);
            mid = C2D_Color32(82, 18, 14, 255);
            low = C2D_Color32(128, 40, 24, 255);
            dream.all = 0;
            for (float &k : dream.w) k = 0;
        }
        if (inEnd) { // a dark purple void
            high = C2D_Color32(8, 4, 16, 255);
            mid = C2D_Color32(24, 12, 40, 255);
            low = C2D_Color32(48, 26, 70, 255);
        }
        for (int i = 0; i < 3; i++) waterSky[i] = (mid >> (8 * i)) & 255;
        skyZoom = scoping ? tanf(C3D_AngleFromDegrees(fovDegrees[fovPick]) / 2) / tanf(C3D_AngleFromDegrees(10) / 2) : 1;
        C2D_TargetClear(top, low);
        C2D_SceneBegin(top);
        C2D_Flush(); // sky, sun and moon are painted behind the blocks
        C3D_DepthTest(false, GPU_ALWAYS, GPU_WRITE_COLOR);
        float horizon = 120 + sps / cps * 230 * skyZoom; // the glow follows where you look
        if (horizon > 170) C2D_DrawRectSolid(0, 0, 0, 400, horizon - 170, high);
        C2D_DrawRectangle(0, horizon - 170, 0, 400, 110, high, high, mid, mid);
        C2D_DrawRectangle(0, horizon - 60, 0, 400, 60, mid, mid, low, low);
        dreamStars(dream, cam, (now % 600000) / 1000.0f);
        if (dream.all > 0.05f) dreamSunMoon(dream, cam);
        else for (int i = 0; i < 2 && !inNether; i++) {
            float sign = i ? -1 : 1, dx = cosf(angle) * sign, dy = sunH * sign;
            float ahead = sy * cps * dx + sps * dy;
            if (ahead < 0.3f || gloom > 0.3f) continue; // hidden by clouds
            float px = 200 + (cy * dx) / ahead * 230 * skyZoom, py = 120 - (-sps * sy * dx + cps * dy) / ahead * 230 * skyZoom;
            float r = i ? 9 : 11;
            if (!i && cocoOn()) { cocoSun(px, py); continue; }
            for (int g = 5; g > 0; g--) // soft glow, warm at sunset
                C2D_DrawCircleSolid(px, py, 0, r + g * (i ? 3 : 8), i ? C2D_Color32(200, 215, 255, 14) : C2D_Color32(255, 200 + (int)(40 * (1 - dusk)), 120 + (int)(100 * (1 - dusk)), 24));
            C2D_DrawCircleSolid(px, py, 0, r, i ? C2D_Color32(225, 230, 245, 255) : C2D_Color32(255, 242, 190, 255));
        }
        static u64 swayAt = 0;
        bool blow = windOn && (dirty || now - swayAt >= 66); // about 15 times a second
        if (safeLevel < 1 && !inNether && shaderNow() == AERO && dream.all < 0.5f) aeroSky(camYaw, horizon, (now % 600000) / 1000.0f, day, dusk, gloom);
        else if (safeLevel < 1 && !inNether) softClouds(sy, cy, sps, cps, (now % 628000) / 100000.0f, day, dusk, gloom);
        if (stationDirty) dirty = true, stationDirty = false;
        if (lanTick(p, yaw)) dirty = true;
        if (!inNether && !inEnd && tickHunt(dt, p, yaw, msg, sizeof(msg))) dirty = true;
        if (dirty) { // rebuild here: the GPU is done with the last frame
            const u64 redraw = osGetTime();
            verts = mesh(vbo, solid);
            GSPGPU_FlushDataCache(vbo, verts * sizeof(Vtx));
            dirty = false;
            const int took = (int)(osGetTime() - redraw); // temporary: shows how long the lag is
            if (took > 100) snprintf(msg, sizeof(msg), "World redraw: %d ms", took);
        }
        if (blow) {
            swayAt = now;
            swayPlants(vbo, (now % 600000) / 1000.0f, 1 + gloom * 0.8f, eye); // stormier = stronger
            GSPGPU_FlushDataCache(vbo, solid * sizeof(Vtx));
        }
        static u64 portalAt = 0;
        if (portalCount && now - portalAt >= 100) { // swirl the portals
            portalAt = now;
            for (int i = 0; i < portalCount; i++) {
                paintPortal(vbo, portalCells[i], (now % 600000) / 1000.0f);
                GSPGPU_FlushDataCache(vbo + portalCells[i].start, PORTALV * sizeof(Vtx));
            }
        }
        if (fallCount) { // waterfalls pour down
            flowWater(vbo, (now % 600000) / 1000.0f);
            GSPGPU_FlushDataCache(vbo, solid * sizeof(Vtx));
        }
        if (fancyWater && verts > solid) {
            waveWater(vbo, solid, verts, waterTime, eye);
            GSPGPU_FlushDataCache(vbo + solid, (verts - solid) * sizeof(Vtx));
        }
        C2D_Flush();
        C3D_FrameDrawOn(top);
        C3D_BindProgram(&program);
        C3D_AttrInfo *attr = C3D_GetAttrInfo();
        AttrInfo_Init(attr);
        AttrInfo_AddLoader(attr, 0, GPU_FLOAT, 3);
        AttrInfo_AddLoader(attr, 1, GPU_FLOAT, 2);
        AttrInfo_AddLoader(attr, 2, GPU_UNSIGNED_BYTE, 4);
        C3D_BufInfo *buffers = C3D_GetBufInfo();
        BufInfo_Init(buffers);
        BufInfo_Add(buffers, vbo, sizeof(Vtx), 3, 0x210);
        C3D_TexBind(0, &tex);
        C3D_TexEnv *env = C3D_GetTexEnv(0);
        C3D_TexEnvInit(env);
        C3D_TexEnvSrc(env, C3D_Both, GPU_TEXTURE0, GPU_PRIMARY_COLOR);
        C3D_TexEnvFunc(env, C3D_Both, GPU_MODULATE);
        for (int i = 1; i < 6; i++) C3D_TexEnvInit(C3D_GetTexEnv(i));
        float lr = fx ? fx->v[0] / 100.0f : 1, lg = fx ? fx->v[1] / 100.0f : 1, lb = fx ? fx->v[2] / 100.0f : 1;
        float dim = 1 - 0.35f * gloom;
        lr *= dim; lg *= dim; lb *= dim;
        float light[3] = {(0.34f + 0.66f * day) * lr, (0.3f + 0.66f * day) * lg, (0.45f + 0.47f * day) * lb};
        for (int i = 0; i < 3; i++) light[i] = DREAM(dream, light[i], light[i]);
        if (inNether) { light[0] = 0.9f; light[1] = 0.62f; light[2] = 0.58f; }
        if (inEnd) { light[0] = 0.85f; light[1] = 0.78f; light[2] = 0.95f; }
        C3D_FVUnifSet(GPU_VERTEX_SHADER, skyLoc, light[0], light[1], light[2], 1);
        bool hazy = fx || dream.all > 0.05f;
        static C3D_FogLut dreamFog;
        static int dreamHaze = -1;
        if (dream.all > 0.05f) {
            int want = (int)DREAM(dream, fx ? (float)fx->v[9] : 4.0f, haze);
            if (want != dreamHaze) { dreamHaze = want; FogLut_Exp(&dreamFog, want / 1000.0f, 1.5f, 0.1f, 80.0f); }
        }
        if (hazy) { // distance haze in the horizon color
            C3D_FogGasMode(GPU_FOG, GPU_PLAIN_DENSITY, false);
            C3D_FogColor(low & 0xFFFFFF);
            C3D_FogLutBind(dream.all > 0.05f ? &dreamFog : &fogLut);
        }
        C3D_AlphaBlend(GPU_BLEND_ADD, GPU_BLEND_ADD, GPU_SRC_ALPHA, GPU_ONE_MINUS_SRC_ALPHA, GPU_ONE, GPU_ZERO);
        C3D_CullFace(GPU_CULL_NONE);
        C3D_DepthTest(true, GPU_GREATER, GPU_WRITE_ALL);

        C3D_Mtx proj, view, mvp;
        Mtx_PerspTilt(&proj, C3D_AngleFromDegrees(scoping ? 10 : fovDegrees[fovPick]), C3D_AspectRatioTop, 0.1f, 80.0f, false);
        float axes[3][3] = {{cy, 0, -sy}, {-sps * sy, cps, -sps * cy}, {-sy * cps, -sps, -cy * cps}};
        Mtx_Identity(&view);
        for (int i = 0; i < 3; i++)
            view.r[i] = FVec4_New(axes[i][0], axes[i][1], axes[i][2],
                                  -(axes[i][0] * eye[0] + axes[i][1] * eye[1] + axes[i][2] * eye[2]));
        Mtx_Multiply(&mvp, &proj, &view);
        C3D_FVUnifMtx4x4(GPU_VERTEX_SHADER, loc, &mvp);
        bool holdingLantern = hand < 0 && pick == LANTERN && (creative || have[pick] > 0);
        if (holdingLantern) C3D_FVUnifSet(GPU_VERTEX_SHADER, lampLoc, p[0], p[1] + 1.2f, p[2], 1.0f / 10); // reaches 10 blocks
        else C3D_FVUnifSet(GPU_VERTEX_SHADER, lampLoc, 0, -1000, 0, 1);
        // clouds first, so the world is drawn over them
        C3D_FogGasMode(GPU_NO_FOG, GPU_PLAIN_DENSITY, false);
        C3D_FVUnifSet(GPU_VERTEX_SHADER, skyLoc, 1, 1, 1, 1);
        // then back to the world's settings
        BufInfo_Init(buffers);
        BufInfo_Add(buffers, vbo, sizeof(Vtx), 3, 0x210);
        C3D_TexBind(0, &tex);
        C3D_TexEnvInit(env);
        C3D_TexEnvSrc(env, C3D_Both, GPU_TEXTURE0, GPU_PRIMARY_COLOR);
        C3D_TexEnvFunc(env, C3D_Both, GPU_MODULATE);
        C3D_FVUnifSet(GPU_VERTEX_SHADER, skyLoc, light[0], light[1], light[2], 1);
        if (hazy) C3D_FogGasMode(GPU_FOG, GPU_PLAIN_DENSITY, false);
        C3D_DepthTest(true, GPU_GREATER, GPU_WRITE_ALL);
        C3D_AlphaTest(true, GPU_GREATER, 127);
        if (solid) C3D_DrawArrays(GPU_TRIANGLES, 0, solid);
        drawTvs(buffers, vbo, &tex, eye);
        if (lanThere && lanVbo) { // the other player
            const int count = playerMesh(lanVbo, lanPos[0], lanPos[1], lanPos[2], lanPos[3], 0, false);
            GSPGPU_FlushDataCache(lanVbo, count * sizeof(Vtx));
            BufInfo_Init(buffers);
            BufInfo_Add(buffers, lanVbo, sizeof(Vtx), 3, 0x210);
            C3D_SetBufInfo(buffers);
            C3D_DrawArrays(GPU_TRIANGLES, 0, count);
            BufInfo_Init(buffers);
            BufInfo_Add(buffers, vbo, sizeof(Vtx), 3, 0x210);
            C3D_SetBufInfo(buffers);
        }
        mobCamYaw = camYaw;
        mobEye[0] = p[0], mobEye[1] = p[2];
        int mobVerts = inEnd ? dragonMesh(mobVbo) : mobMesh(mobVbo);
        if (mobVerts && safeLevel < 4) {
            GSPGPU_FlushDataCache(mobVbo, mobVerts * sizeof(Vtx));
            BufInfo_Init(buffers);
            BufInfo_Add(buffers, mobVbo, sizeof(Vtx), 3, 0x210);
            C3D_SetBufInfo(buffers);
            C3D_DrawArrays(GPU_TRIANGLES, 0, mobVerts);
            BufInfo_Init(buffers); // back to the world
            BufInfo_Add(buffers, vbo, sizeof(Vtx), 3, 0x210);
            C3D_SetBufInfo(buffers);
        }
        float moved = fabsf(p[0] - lastX) + fabsf(p[2] - lastZ);
        float walked = hypotf(p[0] - lastX, p[2] - lastZ);
        lastX = p[0]; lastZ = p[2];
        // water, like Minecraft: a splash going in, then strokes while you swim or jump around
        {
            static bool wasWet = false;
            static float splashWait = 0, strokeWait = 0;
            const bool wetNow = !inLava && isWet(get((int)floorf(p[0]), (int)floorf(p[1] + 0.1f), (int)floorf(p[2])));
            if (splashWait > 0) splashWait -= dt;
            if (strokeWait > 0) strokeWait -= dt;
            if (!sitting && !boat.riding && !cart.riding) {
                if (wetNow && !wasWet && splashWait <= 0) playSfx(SFX_SPLASH), splashWait = 0.8f, strokeWait = 0.7f;
                else if (wetNow && strokeWait <= 0 && ((walked > 0.005f && walked < 1) || (held & (KEY_DUP | KEY_A))))
                    playSfx(SFX_SWIM), strokeWait = 0.65f;
            }
            wasWet = wetNow;
        }
        // footsteps, like Minecraft: quiet when crouching, swimming, flying or jumping
        if (walked > 0.005f && walked < 1 && !crouch && !sitting && !swim && blocked(p[0], p[1] - 0.1f, p[2])) {
            stepDist += walked;
            if (stepDist >= 1.7f) {
                stepDist = 0;
                int x = (int)floorf(p[0]), z = (int)floorf(p[2]);
                int on = get(x, (int)floorf(p[1] + 0.05f), z); // a rug is at your feet, not under them
                if (on != RUG) on = get(x, (int)floorf(p[1] - 0.1f), z);
                if (on == AMETHYST) playSfx(SFX_AMETSTEP);
                else playStep(stepSound(on));
            }
        }
        static float chimeWait = 0; // a wind chime nearby rings now and then
        if ((chimeWait -= dt) <= 0) {
            chimeWait = 5;
            bool near = false;
            for (int x = -4; x <= 4 && !near; x++)
                for (int y = -2; y <= 4 && !near; y++)
                    for (int z = -4; z <= 4 && !near; z++) near = decoAt((int)p[0] + x, (int)p[1] + y, (int)p[2] + z) == WINDCHIME;
            if (near) playSfx(SFX_CHIME);
        }
        stride = moved > 0.005f && !sitting ? stride + dt * 9 : 0;
        CatFrame cat = {};
        if (asCat && viewMode && playerVbo) cat = punchCatFrame(viewMode == 1);
        if (cat.tex) {
            int count = punchCatMesh(playerVbo, body, camYaw, cat);
            GSPGPU_FlushDataCache(playerVbo, count * sizeof(Vtx));
            BufInfo_Init(buffers);
            BufInfo_Add(buffers, playerVbo, sizeof(Vtx), 3, 0x210);
            C3D_SetBufInfo(buffers);
            C3D_TexBind(0, cat.tex);
            C3D_DrawArrays(GPU_TRIANGLES, 0, count);
            C3D_TexBind(0, &tex);
            BufInfo_Init(buffers);
            BufInfo_Add(buffers, vbo, sizeof(Vtx), 3, 0x210);
            C3D_SetBufInfo(buffers);
        } else if (viewMode && playerVbo) {
            armorWorn = gear[1];
            wingsWorn = !elytraWorn(gear[0]) ? 0 : !gliding ? 1 : boost > 0 ? 3 : 2;
            int count = playerMesh(playerVbo, body[0], body[1] + (rideMob >= 0 ? 0.8f : 0), body[2], bodyYaw, gliding ? 0 : sinf(stride) * 0.7f, sitting || boat.riding || cart.riding || rideMob >= 0);
            wingsWorn = 0;
            GSPGPU_FlushDataCache(playerVbo, count * sizeof(Vtx));
            BufInfo_Init(buffers);
            BufInfo_Add(buffers, playerVbo, sizeof(Vtx), 3, 0x210);
            C3D_SetBufInfo(buffers);
            C3D_DrawArrays(GPU_TRIANGLES, 0, count);
            BufInfo_Init(buffers);
            BufInfo_Add(buffers, vbo, sizeof(Vtx), 3, 0x210);
            C3D_SetBufInfo(buffers);
        }
        static Vtx *cartVbo = nullptr;
        if (cart.owned && !inNether) {
            if (!cartVbo) cartVbo = (Vtx *)linearAlloc(CARTV * sizeof(Vtx));
            if (cartVbo) {
                int count = cartMesh(cartVbo);
                GSPGPU_FlushDataCache(cartVbo, count * sizeof(Vtx));
                BufInfo_Init(buffers);
                BufInfo_Add(buffers, cartVbo, sizeof(Vtx), 3, 0x210);
                C3D_SetBufInfo(buffers);
                C3D_DrawArrays(GPU_TRIANGLES, 0, count);
            }
        }
        static Vtx *nameVbo = nullptr;
        if (!inNether) {
            if (!nameVbo) nameVbo = (Vtx *)linearAlloc(NAMEV * sizeof(Vtx));
            const int count = nameVbo ? dogNameMesh(nameVbo, camYaw) : 0;
            if (count) {
                GSPGPU_FlushDataCache(nameVbo, count * sizeof(Vtx));
                BufInfo_Init(buffers);
                BufInfo_Add(buffers, nameVbo, sizeof(Vtx), 3, 0x210);
                C3D_SetBufInfo(buffers);
                C3D_DrawArrays(GPU_TRIANGLES, 0, count);
            }
        }
        static Vtx *boatVbo = nullptr;
        if (boat.there && !inNether) {
            if (!boatVbo) boatVbo = (Vtx *)linearAlloc(BOATV * sizeof(Vtx));
            if (boatVbo) {
                int count = boatMesh(boatVbo, boat);
                GSPGPU_FlushDataCache(boatVbo, count * sizeof(Vtx));
                BufInfo_Init(buffers);
                BufInfo_Add(buffers, boatVbo, sizeof(Vtx), 3, 0x210);
                C3D_SetBufInfo(buffers);
                C3D_DrawArrays(GPU_TRIANGLES, 0, count);
                BufInfo_Init(buffers);
                BufInfo_Add(buffers, vbo, sizeof(Vtx), 3, 0x210);
                C3D_SetBufInfo(buffers);
            }
        }
        static Vtx *fxVbo = nullptr; // lava and llama spit
        if (!fxVbo) fxVbo = (Vtx *)linearAlloc(FXV * sizeof(Vtx));
        if (fxVbo) {
            const int count = fxMesh(fxVbo, p, (osGetTime() % 62832) / 1000.0f);
            if (count) {
                GSPGPU_FlushDataCache(fxVbo, count * sizeof(Vtx));
                BufInfo_Init(buffers);
                BufInfo_Add(buffers, fxVbo, sizeof(Vtx), 3, 0x210);
                C3D_SetBufInfo(buffers);
                C3D_DrawArrays(GPU_TRIANGLES, 0, count);
                BufInfo_Init(buffers);
                BufInfo_Add(buffers, vbo, sizeof(Vtx), 3, 0x210);
                C3D_SetBufInfo(buffers);
            }
        }
        static Vtx *dogVbo = nullptr;
        if (!inNether && safeLevel < 4) {
            if (!dogVbo) dogVbo = (Vtx *)linearAlloc(DOGV * sizeof(Vtx));
            int count = dogVbo ? dogMesh(dogVbo, (now % 62832) / 1000.0f) : 0;
            if (count) {
                GSPGPU_FlushDataCache(dogVbo, count * sizeof(Vtx));
                BufInfo_Init(buffers);
                BufInfo_Add(buffers, dogVbo, sizeof(Vtx), 3, 0x210);
                C3D_SetBufInfo(buffers);
                C3D_DrawArrays(GPU_TRIANGLES, 0, count);
                BufInfo_Init(buffers);
                BufInfo_Add(buffers, vbo, sizeof(Vtx), 3, 0x210);
                C3D_SetBufInfo(buffers);
            }
        }
        if (smileyOn()) {
            drawSmiley(buffers, camYaw, inNether || sinf(dayTime / DAY * 6.2832f) < 0);
            C3D_TexBind(0, &tex);
            BufInfo_Init(buffers);
            BufInfo_Add(buffers, vbo, sizeof(Vtx), 3, 0x210);
            C3D_SetBufInfo(buffers);
        }
        if (safeLevel < 4 && !inNether) drawPets(buffers, vbo, &tex, camYaw), drawSweet(buffers, vbo, &tex, camYaw);
        C3D_DepthTest(true, GPU_GREATER, GPU_WRITE_COLOR); // water doesn't hide things
        static Vtx *shadowVbo = nullptr;
        if (!shadowVbo) shadowVbo = (Vtx *)linearAlloc(SHADOWV * sizeof(Vtx));
        if (shadowVbo && safeLevel < 4) {
            int count = 0;
            if (!sitting && !boat.riding && !cart.riding) // you, also in first person: round, like the mobs'
                roundShadow(shadowVbo, count, body[0], body[1], body[2], 0.4f);
            for (int i = 0; i < MAXMOB; i++)
                if (mobs[i].alive && !swims(mobs[i].type)) {
                    const int t = mobs[i].type;
                    float size = t == IRONGOLEM ? 0.75f : t == SPIDER || t == CAMEL || t == SNIFFER ? 0.65f : mobTall[t] < 0.65f ? 0.25f : 0.4f;
                    roundShadow(shadowVbo, count, mobs[i].x, mobs[i].y, mobs[i].z, mobs[i].baby > 0 ? size * 0.55f : size);
                }
            if (!inNether && dogVbo)
                for (int i = 0; i < DOGS; i++)
                    if (dogs[i].there) castShadow(shadowVbo, count, dogVbo + dogFrom[i], dogFrom[i + 1] - dogFrom[i], dogs[i].x, dogs[i].y, dogs[i].z);
            if (!inNether)
                for (const Pet &p : pets)
                    if (p.count && !p.hidden && !p.still) castShadow(shadowVbo, count, p.draw, p.count, p.x, p.y, p.z);
            if (count) {
                GSPGPU_FlushDataCache(shadowVbo, count * sizeof(Vtx));
                BufInfo_Init(buffers);
                BufInfo_Add(buffers, shadowVbo, sizeof(Vtx), 3, 0x210);
                C3D_SetBufInfo(buffers);
                // writing depth means overlapping parts of one shadow darken the ground only once
                C3D_DepthTest(true, GPU_GREATER, GPU_WRITE_ALL);
                C3D_DrawArrays(GPU_TRIANGLES, 0, count);
                C3D_DepthTest(true, GPU_GREATER, GPU_WRITE_COLOR);
                BufInfo_Init(buffers); // back to the world
                BufInfo_Add(buffers, vbo, sizeof(Vtx), 3, 0x210);
                C3D_SetBufInfo(buffers);
            }
        }
        if (fancyWater) {
            waterTime += dt;
            C3D_AlphaTest(false, GPU_ALWAYS, 0); // this water is more see-through than the cut-out limit
        }
        if (shaderNow() == 2 && fx && !inNether) // Clear Day: the water keeps its old light, not the warm one
            C3D_FVUnifSet(GPU_VERTEX_SHADER, skyLoc, light[0] * 110 / 118, light[1] * 110 / 108, light[2] * 112 / 96, 1);
        if (verts > solid) C3D_DrawArrays(GPU_TRIANGLES, solid, verts - solid);
        if (weather) drawRain(eye, sy, cy, (now % 600000) / 1000.0f, weather == 2, &tex);
        fwTrail = gliding && boost > 0;
        fwTrailAt[0] = p[0], fwTrailAt[1] = p[1] + 0.6f, fwTrailAt[2] = p[2], fwTrailYaw = yaw;
        drawFireworks(sy, cy, dt, &tex);

        C3D_FogGasMode(GPU_NO_FOG, GPU_PLAIN_DENSITY, false);
        C3D_AlphaTest(false, GPU_ALWAYS, 0);
        C2D_Prepare(); // back to 2D
        C2D_SceneBegin(top);
        C3D_DepthTest(false, GPU_ALWAYS, GPU_WRITE_ALL);
        float sec = (now % 600000) / 1000.0f;
        { // cracks and flying bits go first, so your arm is drawn over them
            const bool on = mineTime > 0 && mineCell[1] >= 0;
            const int t = on ? get(mineCell[0], mineCell[1], mineCell[2]) : AIR;
            const int *c = rgb[t == GRASS ? DIRT : t];
            const int lit[3] = {(int)(c[0] * light[0]), (int)(c[1] * light[1]), (int)(c[2] * light[2])};
            const float focal = 120 / tanf(C3D_AngleFromDegrees(scoping ? 10 : fovDegrees[fovPick]) / 2);
            drawMining(dt, cam, eye, focal, on ? mineCell : nullptr, mineN, on ? mineTime / mineNeed : 0, lit, particles);
        }
        if (!scoping) {
            drawCamp(cam, eye, sec);
            drawShadow(dt, cam, eye);
            drawGun(dt);
            drawKatana(dt);
        }
        if (isWet(get((int)floorf(eye[0]), (int)floorf(eye[1]), (int)floorf(eye[2])))) // under water
            C2D_DrawRectSolid(0, 0, 0, 400, 240, C2D_Color32(20, 160, 175, 75));
        if (!scoping && safeLevel < 1 && shaderQuality == 2 && !isWet(get((int)floorf(eye[0]), (int)floorf(eye[1]), (int)floorf(eye[2])))) {
            auto open = [&](float x, float y, float z) { return !isCube(get((int)floorf(x), (int)floorf(y), (int)floorf(z))); };
            dreamWash(dream);
            dreamSparkles(dream, cam, eye, sec,
                [&](float x, float z, float &top) {
                    for (int y = (int)floorf(eye[1]); y >= 0 && y > eye[1] - 14; y--) {
                        int t = get((int)floorf(x), y, (int)floorf(z));
                        if (isWet(t)) { top = y + 0.9f; return !isWet(get((int)floorf(x), y + 1, (int)floorf(z))); }
                        if (isCube(t)) break;
                    }
                    return false;
                },
                [&](float x, float y, float z) {
                    for (int k = 1; k < 24; k++) {
                        float f = k / 24.0f;
                        if (!open(eye[0] + (x - eye[0]) * f, eye[1] + (y - eye[1]) * f, eye[2] + (z - eye[2]) * f)) return false;
                    }
                    return true;
                });
            dreamBloom(dream, cam, [&](float dx, float dy) {
                for (float k = 0.5f; k < 30; k += 0.5f)
                    if (!open(eye[0] + dx * k, eye[1] + dy * k, eye[2])) return false;
                return true;
            });
        }
        if (sakura && !inNether) { // petals fall from cherry leaves only, down to whatever is below
            int shown = 0;
            const int ex = (int)eye[0], ez = (int)eye[2];
            for (int x = ex - 8; x <= ex + 8 && shown < 24; x++)
                for (int z = ez - 8; z <= ez + 8 && shown < 24; z++) {
                    if (x < 0 || z < 0 || x >= W || z >= D) continue;
                    for (int y = H - 1; y > 0; y--) {
                        const int t = map[x][y][z];
                        if (!(t == LEAFP || (t == LEAF && off[x][y][z] < 2)) || map[x][y - 1][z]) continue;
                        const int key = x * 73 + y * 31 + z * 151;
                        if (key % 7) continue; // only some leaves shed
                        int ground = y - 1;
                        while (ground > 0 && !map[x][ground - 1][z]) ground--;
                        const float fall = fmodf(sec * 0.9f + (key % 100) * 0.13f, (float)(y - ground));
                        const float at[3] = {x + 0.5f + sinf(sec * 1.4f + key) * 0.35f, y - fall,
                                             z + 0.5f + cosf(sec * 1.1f + key) * 0.35f};
                        float d[3] = {at[0] - eye[0], at[1] - eye[1], at[2] - eye[2]}, px, py;
                        const float len = sqrtf(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]);
                        if (len < 0.8f) continue;
                        for (float &k : d) k /= len;
                        if (!dreamProject(cam, d[0], d[1], d[2], px, py)) continue;
                        const Hit wall = trace(eye, d, len);
                        if (wall.block && isCube(wall.block) && wall.dist < len) continue;
                        const float r = len > 10 ? 1.0f : len < 3.5f ? 3.0f : 10.5f / len;
                        C2D_DrawEllipseSolid(px - r, py - r * 0.6f, 0, r * 2, r * 1.3f, C2D_Color32(255, 165, 205, 235));
                        shown++;
                    }
                }
        }
        if (!sitting && !viewMode && !scoping) { // your arm, in your character's skin color, and the block you're holding
            u32 armColor = 0xFF000000; // the same light as the blocks: shader, day and night
            for (int k = 0; k < 3; k++) {
                int v = (int)(((handColor >> (8 * k)) & 255) * light[k]);
                armColor |= (u32)(v > 255 ? 255 : v) << (8 * k);
            }
            u32 shade = (((armColor & 0xFEFEFE) >> 1) + ((armColor & 0xFCFCFC) >> 2)) | 0xFF000000;
            float reach = sinf(swing * 3.1416f), ox = -45 * reach, oy = -18 * reach;
            C2D_DrawTriangle(300 + ox, 240, armColor, 318 + ox, 178 + oy, armColor, 352 + ox, 188 + oy, armColor, 0);
            C2D_DrawTriangle(300 + ox, 240, armColor, 352 + ox, 188 + oy, armColor, 344 + ox, 240, armColor, 0);
            C2D_DrawTriangle(352 + ox, 188 + oy, shade, 370 + ox, 200 + oy, shade, 344 + ox, 240, shade, 0);
            C2D_DrawTriangle(370 + ox, 200 + oy, shade, 372 + ox, 240, shade, 344 + ox, 240, shade, 0);
            if (safeLevel < 2 && heldVbo && (hand >= 0 || (pick != WATER && (creative || have[pick])))) { // the thing you're holding, in 3D
                int want = hand >= 0 ? 1000 + hand : pick; // 1000 and up = tools and food
                if (hand == 0 || hand == 13) want += 1000 * upGet(toolsShown, hand ? SWORD_TIER : PICK_TIER); // redraw on a new tier
                if (heldType != want) {
                    heldVerts = hand >= SWEET_HAND ? sweetMesh(heldVbo, hand - SWEET_HAND) : hand >= 0 ? itemMesh(heldVbo, hand) : pick == LANTERN ? lanternHeld(heldVbo) : heldMesh(heldVbo, pick);
                    heldType = want;
                    GSPGPU_FlushDataCache(heldVbo, heldVerts * sizeof(Vtx));
                }
                if (hand < 0 && pick == LANTERN) { // soft orange halo behind it, stronger in the dark
                    float dark = 1 - (day < 0 ? 0 : day > 1 ? 1 : day);
                    float hx = 330 - 45 * reach, hy = 170 - 17 * reach;
                    for (int g = 7; g > 0; g--)
                        C2D_DrawCircleSolid(hx, hy, 0, 12 + g * 10, C2D_Color32(255, 150, 45, (u8)(4 + dark * 14)));
                }
                C2D_Flush();
                C3D_BindProgram(&program);
                C3D_AttrInfo *a = C3D_GetAttrInfo();
                AttrInfo_Init(a);
                AttrInfo_AddLoader(a, 0, GPU_FLOAT, 3);
                AttrInfo_AddLoader(a, 1, GPU_FLOAT, 2);
                AttrInfo_AddLoader(a, 2, GPU_UNSIGNED_BYTE, 4);
                C3D_BufInfo *b = C3D_GetBufInfo();
                BufInfo_Init(b);
                BufInfo_Add(b, heldVbo, sizeof(Vtx), 3, 0x210);
                C3D_TexBind(0, &tex);
                C3D_TexEnv *e = C3D_GetTexEnv(0);
                C3D_TexEnvInit(e);
                C3D_TexEnvSrc(e, C3D_Both, GPU_TEXTURE0, GPU_PRIMARY_COLOR);
                C3D_TexEnvFunc(e, C3D_Both, GPU_MODULATE);
                C3D_FVUnifSet(GPU_VERTEX_SHADER, skyLoc, light[0], light[1], light[2], 1);
                float toMouth = eating > 0 ? (eating < 0.25f ? eating * 4 : 1) : 0; // food moves in and bobs
                float chew = eating > 0 ? 0.05f * sinf(eating * 25) : 0;
                C3D_Mtx handMtx, handMvp;
                Mtx_Identity(&handMtx);
                Mtx_Translate(&handMtx, 0.68f - 0.23f * reach - 0.5f * toMouth, -0.26f + 0.09f * reach - 0.08f * toMouth + chew, -1.2f, true);
                Mtx_RotateX(&handMtx, 0.3f - 0.6f * reach, true);
                Mtx_RotateY(&handMtx, hand >= 0 ? 0.35f : 0.7f, true); // flat items face you more
                Mtx_Scale(&handMtx, 0.34f, 0.34f, 0.34f);
                Mtx_Multiply(&handMvp, &proj, &handMtx);
                C3D_FVUnifMtx4x4(GPU_VERTEX_SHADER, loc, &handMvp);
                C3D_FVUnifSet(GPU_VERTEX_SHADER, lampLoc, 0, -1000, 0, 1); // the model lights itself
                C3D_DepthTest(true, GPU_GREATER, GPU_WRITE_ALL);
                C3D_DepthMap(true, -0.05f, 0.95f); // always in front of the world, so walls don't cut into it
                C3D_AlphaTest(true, GPU_GREATER, 127);
                C3D_DrawArrays(GPU_TRIANGLES, 0, heldVerts);
                C3D_DepthMap(true, -1.0f, 0.0f);
                C3D_AlphaTest(false, GPU_ALWAYS, 0);
                C2D_Prepare(); // back to 2D
                C2D_SceneBegin(top);
                C3D_DepthTest(false, GPU_ALWAYS, GPU_WRITE_ALL);
            }
            for (int i = 0; eating > 0.25f && i < 8; i++) { // crumbs
                float fall = fmodf(eating * 2.2f + i * 0.13f, 1.0f);
                C2D_DrawRectSolid(232 + (i - 4) * 9 * (0.4f + fall), 170 + fall * fall * 70, 0, 3, 3,
                                  C2D_Color32(214, 156, 82, 255));
            }
        }
        updateOrbs(dt, p);
        if (!scoping) drawOrbs(cam, eye);
        updateDrops(dt, p);
        if (!scoping) drawDrops(cam, eye, rgb);
        if (scoping) { // the round spyglass view: black outside, a brass rim
            auto ring = [&](float in, float out, u32 c) {
                for (int i = 0; i < 40; i++) {
                    const float a = i * 0.15708f, b = a + 0.15708f;
                    const float ax = cosf(a), ay = sinf(a), bx = cosf(b), by = sinf(b);
                    C2D_DrawTriangle(200 + ax * in, 120 + ay * in, c, 200 + ax * out, 120 + ay * out, c, 200 + bx * out, 120 + by * out, c, 0);
                    C2D_DrawTriangle(200 + ax * in, 120 + ay * in, c, 200 + bx * out, 120 + by * out, c, 200 + bx * in, 120 + by * in, c, 0);
                }
            };
            ring(112, 250, C2D_Color32(0, 0, 0, 255));
            ring(108, 113, C2D_Color32(204, 118, 60, 255));
            ring(106, 108, C2D_Color32(80, 46, 30, 200));
        }
        if (!creative && !invOpen) { // XP bar at the bottom of the top screen
            C2D_DrawRectSolid(99, 229, 0, 202, 7, C2D_Color32(20, 30, 15, 220));
            C2D_DrawRectSolid(100, 230, 0, 200.0f * xpPoints / xpNeed(xpLevel), 5, C2D_Color32(128, 255, 32, 255));
            for (int i = 1; i < 10; i++) C2D_DrawRectSolid(100 + i * 20, 230, 0, 1, 5, C2D_Color32(20, 30, 15, 220));
            if (xpLevel > 0) {
                char num[12];
                snprintf(num, sizeof(num), "%d", xpLevel);
                C2D_Text t;
                C2D_TextBufClear(tb);
                C2D_TextParse(&t, tb, num);
                C2D_DrawText(&t, C2D_WithColor | C2D_AlignCenter, 201, 215, 0, 0.5f, 0.5f, C2D_Color32(0, 40, 0, 255));
                C2D_DrawText(&t, C2D_WithColor | C2D_AlignCenter, 200, 214, 0, 0.5f, 0.5f, C2D_Color32(128, 255, 32, 255));
            }
        }
        if (flash > 0) C2D_DrawRectSolid(0, 0, 0, 400, 240, C2D_Color32(255, 255, 255, (u8)(flash * 180)));
        if (showCoords) {
            char where[48];
            snprintf(where, sizeof(where), "X %d  Y %d  Z %d", (int)p[0], (int)p[1], (int)p[2]);
            C2D_Text t;
            C2D_TextBufClear(tb);
            C2D_TextParse(&t, tb, where);
            C2D_DrawText(&t, C2D_WithColor, 6, 222, 0, 0.45f, 0.45f, C2D_Color32(255, 255, 255, 255));
        }
        if (shaderNow() == AERO && shaderQuality == 2 && safeLevel < 1 && !weather && !inNether) aeroBubbles(sec);
        if (redFlash > 0) C2D_DrawRectSolid(0, 0, 0, 400, 240, C2D_Color32(220, 20, 20, (u8)(redFlash * 110)));
        if (scoping) {}
        else if (viewMode != 2 && cocoOn()) cocoDraw(coCross, 15, 192.5f, 112.5f, 1);
        else if (viewMode != 2) C2D_DrawRectSolid(196, 119, 0, 8, 2, C2D_Color32(255, 255, 255, 255));
        if (!scoping && viewMode != 2 && !cocoOn()) C2D_DrawRectSolid(199, 116, 0, 2, 8, C2D_Color32(255, 255, 255, 255));
        viewMode = realView;
        if (!invOpen) bw::chatDraw();

        if (invOpen) { // cottage inventory: your tools, you in your skin, materials and everything you carry
            static const short ivy[][7] = {
                {69, 119, 4, 1, 140, 160, 90}, {70, 117, 2, 2, 118, 142, 70}, {69, 208, 4, 1, 140, 160, 90}, {70, 206, 2, 2, 118, 142, 70},
                {73, 119, 4, 1, 140, 160, 90}, {74, 120, 2, 2, 118, 142, 70}, {73, 208, 4, 1, 140, 160, 90}, {74, 206, 2, 2, 118, 142, 70},
                {77, 119, 4, 1, 140, 160, 90}, {78, 120, 2, 2, 118, 142, 70}, {77, 208, 4, 1, 140, 160, 90}, {78, 206, 2, 2, 118, 142, 70},
                {81, 119, 4, 1, 140, 160, 90}, {82, 120, 2, 2, 118, 142, 70}, {81, 208, 4, 1, 140, 160, 90}, {82, 209, 2, 2, 118, 142, 70},
                {85, 119, 4, 1, 140, 160, 90}, {86, 117, 2, 2, 118, 142, 70}, {85, 208, 4, 1, 140, 160, 90}, {86, 206, 2, 2, 118, 142, 70},
                {89, 119, 4, 1, 140, 160, 90}, {90, 120, 2, 2, 118, 142, 70}, {89, 208, 4, 1, 140, 160, 90}, {90, 206, 2, 2, 118, 142, 70},
                {90, 207, 2, 3, 186, 140, 190}, {93, 119, 4, 1, 140, 160, 90}, {94, 117, 2, 2, 118, 142, 70}, {93, 208, 4, 1, 140, 160, 90},
                {94, 206, 2, 2, 118, 142, 70}, {97, 119, 4, 1, 140, 160, 90}, {98, 120, 2, 2, 118, 142, 70}, {97, 208, 4, 1, 140, 160, 90},
                {98, 209, 2, 2, 118, 142, 70}, {101, 119, 4, 1, 140, 160, 90}, {102, 120, 2, 2, 118, 142, 70}, {101, 208, 4, 1, 140, 160, 90},
                {102, 209, 2, 2, 118, 142, 70}, {105, 119, 4, 1, 140, 160, 90}, {106, 117, 2, 2, 118, 142, 70}, {105, 208, 4, 1, 140, 160, 90},
                {106, 206, 2, 2, 118, 142, 70}, {106, 207, 2, 3, 186, 140, 190}, {109, 119, 4, 1, 140, 160, 90}, {110, 120, 2, 2, 118, 142, 70},
                {109, 208, 4, 1, 140, 160, 90}, {110, 209, 2, 2, 118, 142, 70}, {113, 119, 4, 1, 140, 160, 90}, {114, 120, 2, 2, 118, 142, 70},
                {113, 208, 4, 1, 140, 160, 90}, {114, 209, 2, 2, 118, 142, 70}, {117, 119, 4, 1, 140, 160, 90}, {118, 120, 2, 2, 118, 142, 70},
                {117, 208, 4, 1, 140, 160, 90}, {118, 209, 2, 2, 118, 142, 70}, {121, 119, 4, 1, 140, 160, 90}, {122, 117, 2, 2, 118, 142, 70},
                {121, 208, 4, 1, 140, 160, 90}, {122, 206, 2, 2, 118, 142, 70}, {125, 119, 4, 1, 140, 160, 90}, {126, 120, 2, 2, 118, 142, 70},
                {125, 208, 4, 1, 140, 160, 90}, {126, 206, 2, 2, 118, 142, 70}, {129, 119, 4, 1, 140, 160, 90}, {130, 117, 2, 2, 118, 142, 70},
                {129, 208, 4, 1, 140, 160, 90}, {130, 209, 2, 2, 118, 142, 70}, {133, 119, 4, 1, 140, 160, 90}, {134, 117, 2, 2, 118, 142, 70},
                {133, 208, 4, 1, 140, 160, 90}, {134, 209, 2, 2, 118, 142, 70}, {134, 207, 2, 3, 186, 140, 190}, {137, 119, 4, 1, 140, 160, 90},
                {138, 117, 2, 2, 118, 142, 70}, {137, 208, 4, 1, 140, 160, 90}, {138, 206, 2, 2, 118, 142, 70}, {138, 207, 2, 3, 186, 140, 190},
                {141, 119, 4, 1, 140, 160, 90}, {142, 120, 2, 2, 118, 142, 70}, {141, 208, 4, 1, 140, 160, 90}, {142, 206, 2, 2, 118, 142, 70},
                {142, 207, 2, 3, 186, 140, 190}, {145, 119, 4, 1, 140, 160, 90}, {146, 117, 2, 2, 118, 142, 70}, {145, 208, 4, 1, 140, 160, 90},
                {146, 209, 2, 2, 118, 142, 70}, {149, 119, 4, 1, 140, 160, 90}, {150, 120, 2, 2, 118, 142, 70}, {149, 208, 4, 1, 140, 160, 90},
                {150, 206, 2, 2, 118, 142, 70}, {153, 119, 4, 1, 140, 160, 90}, {154, 117, 2, 2, 118, 142, 70}, {154, 118, 2, 3, 186, 140, 190},
                {153, 208, 4, 1, 140, 160, 90}, {154, 206, 2, 2, 118, 142, 70}, {157, 119, 4, 1, 140, 160, 90}, {158, 120, 2, 2, 118, 142, 70},
                {157, 208, 4, 1, 140, 160, 90}, {158, 209, 2, 2, 118, 142, 70}, {158, 207, 2, 3, 186, 140, 190}, {161, 119, 4, 1, 140, 160, 90},
                {162, 117, 2, 2, 118, 142, 70}, {161, 208, 4, 1, 140, 160, 90}, {162, 209, 2, 2, 118, 142, 70}, {165, 119, 4, 1, 140, 160, 90},
                {166, 117, 2, 2, 118, 142, 70}, {165, 208, 4, 1, 140, 160, 90}, {166, 209, 2, 2, 118, 142, 70}, {169, 119, 4, 1, 140, 160, 90},
                {170, 120, 2, 2, 118, 142, 70}, {169, 208, 4, 1, 140, 160, 90}, {170, 206, 2, 2, 118, 142, 70}, {173, 119, 4, 1, 140, 160, 90},
                {174, 120, 2, 2, 118, 142, 70}, {173, 208, 4, 1, 140, 160, 90}, {174, 206, 2, 2, 118, 142, 70}, {177, 119, 4, 1, 140, 160, 90},
                {178, 120, 2, 2, 118, 142, 70}, {177, 208, 4, 1, 140, 160, 90}, {178, 209, 2, 2, 118, 142, 70}, {181, 119, 4, 1, 140, 160, 90},
                {182, 117, 2, 2, 118, 142, 70}, {181, 208, 4, 1, 140, 160, 90}, {182, 209, 2, 2, 118, 142, 70}, {182, 207, 2, 3, 186, 140, 190},
                {185, 119, 4, 1, 140, 160, 90}, {186, 117, 2, 2, 118, 142, 70}, {186, 118, 2, 3, 186, 140, 190}, {185, 208, 4, 1, 140, 160, 90},
                {186, 209, 2, 2, 118, 142, 70}, {189, 119, 4, 1, 140, 160, 90}, {190, 120, 2, 2, 118, 142, 70}, {189, 208, 4, 1, 140, 160, 90},
                {190, 209, 2, 2, 118, 142, 70}, {193, 119, 4, 1, 140, 160, 90}, {194, 117, 2, 2, 118, 142, 70}, {193, 208, 4, 1, 140, 160, 90},
                {194, 206, 2, 2, 118, 142, 70}, {197, 119, 4, 1, 140, 160, 90}, {198, 120, 2, 2, 118, 142, 70}, {197, 208, 4, 1, 140, 160, 90},
                {198, 209, 2, 2, 118, 142, 70}, {201, 119, 4, 1, 140, 160, 90}, {202, 120, 2, 2, 118, 142, 70}, {202, 118, 2, 3, 186, 140, 190},
                {201, 208, 4, 1, 140, 160, 90}, {202, 206, 2, 2, 118, 142, 70}, {205, 119, 4, 1, 140, 160, 90}, {206, 120, 2, 2, 118, 142, 70},
                {205, 208, 4, 1, 140, 160, 90}, {206, 209, 2, 2, 118, 142, 70}, {209, 119, 4, 1, 140, 160, 90}, {210, 120, 2, 2, 118, 142, 70},
                {210, 118, 2, 3, 186, 140, 190}, {209, 208, 4, 1, 140, 160, 90}, {210, 206, 2, 2, 118, 142, 70}, {213, 119, 4, 1, 140, 160, 90},
                {214, 117, 2, 2, 118, 142, 70}, {213, 208, 4, 1, 140, 160, 90}, {214, 206, 2, 2, 118, 142, 70}, {217, 119, 4, 1, 140, 160, 90},
                {218, 120, 2, 2, 118, 142, 70}, {217, 208, 4, 1, 140, 160, 90}, {218, 206, 2, 2, 118, 142, 70}, {221, 119, 4, 1, 140, 160, 90},
                {222, 117, 2, 2, 118, 142, 70}, {222, 118, 2, 3, 186, 140, 190}, {221, 208, 4, 1, 140, 160, 90}, {222, 209, 2, 2, 118, 142, 70},
                {225, 119, 4, 1, 140, 160, 90}, {226, 117, 2, 2, 118, 142, 70}, {225, 208, 4, 1, 140, 160, 90}, {226, 206, 2, 2, 118, 142, 70},
                {226, 207, 2, 3, 186, 140, 190}, {229, 119, 4, 1, 140, 160, 90}, {230, 117, 2, 2, 118, 142, 70}, {229, 208, 4, 1, 140, 160, 90},
                {230, 209, 2, 2, 118, 142, 70}, {233, 119, 4, 1, 140, 160, 90}, {234, 117, 2, 2, 118, 142, 70}, {234, 118, 2, 3, 186, 140, 190},
                {233, 208, 4, 1, 140, 160, 90}, {234, 206, 2, 2, 118, 142, 70}, {237, 119, 4, 1, 140, 160, 90}, {238, 117, 2, 2, 118, 142, 70},
                {237, 208, 4, 1, 140, 160, 90}, {238, 209, 2, 2, 118, 142, 70}, {241, 119, 4, 1, 140, 160, 90}, {242, 117, 2, 2, 118, 142, 70},
                {241, 208, 4, 1, 140, 160, 90}, {242, 209, 2, 2, 118, 142, 70}, {245, 119, 4, 1, 140, 160, 90}, {246, 120, 2, 2, 118, 142, 70},
                {245, 208, 4, 1, 140, 160, 90}, {246, 209, 2, 2, 118, 142, 70}, {249, 119, 4, 1, 140, 160, 90}, {250, 120, 2, 2, 118, 142, 70},
                {249, 208, 4, 1, 140, 160, 90}, {250, 209, 2, 2, 118, 142, 70}, {250, 207, 2, 3, 186, 140, 190}, {253, 119, 4, 1, 140, 160, 90},
                {254, 120, 2, 2, 118, 142, 70}, {254, 118, 2, 3, 186, 140, 190}, {253, 208, 4, 1, 140, 160, 90}, {254, 206, 2, 2, 118, 142, 70},
                {257, 119, 4, 1, 140, 160, 90}, {258, 120, 2, 2, 118, 142, 70}, {257, 208, 4, 1, 140, 160, 90}, {258, 206, 2, 2, 118, 142, 70},
                {258, 207, 2, 3, 186, 140, 190}, {261, 119, 4, 1, 140, 160, 90}, {262, 120, 2, 2, 118, 142, 70}, {261, 208, 4, 1, 140, 160, 90},
                {262, 209, 2, 2, 118, 142, 70}, {265, 119, 4, 1, 140, 160, 90}, {266, 117, 2, 2, 118, 142, 70}, {265, 208, 4, 1, 140, 160, 90},
                {266, 209, 2, 2, 118, 142, 70}, {266, 207, 2, 3, 186, 140, 190}, {269, 119, 4, 1, 140, 160, 90}, {270, 117, 2, 2, 118, 142, 70},
                {270, 118, 2, 3, 186, 140, 190}, {269, 208, 4, 1, 140, 160, 90}, {270, 206, 2, 2, 118, 142, 70}, {273, 119, 4, 1, 140, 160, 90},
                {274, 120, 2, 2, 118, 142, 70}, {273, 208, 4, 1, 140, 160, 90}, {274, 206, 2, 2, 118, 142, 70}, {277, 119, 4, 1, 140, 160, 90},
                {278, 117, 2, 2, 118, 142, 70}, {278, 118, 2, 3, 186, 140, 190}, {277, 208, 4, 1, 140, 160, 90}, {278, 209, 2, 2, 118, 142, 70},
                {281, 119, 4, 1, 140, 160, 90}, {282, 117, 2, 2, 118, 142, 70}, {281, 208, 4, 1, 140, 160, 90}, {282, 209, 2, 2, 118, 142, 70},
                {282, 207, 2, 3, 186, 140, 190}, {285, 119, 4, 1, 140, 160, 90}, {286, 117, 2, 2, 118, 142, 70}, {285, 208, 4, 1, 140, 160, 90},
                {286, 209, 2, 2, 118, 142, 70}, {289, 119, 4, 1, 140, 160, 90}, {290, 120, 2, 2, 118, 142, 70}, {289, 208, 4, 1, 140, 160, 90},
                {290, 206, 2, 2, 118, 142, 70}, {293, 119, 4, 1, 140, 160, 90}, {294, 117, 2, 2, 118, 142, 70}, {294, 118, 2, 3, 186, 140, 190},
                {293, 208, 4, 1, 140, 160, 90}, {294, 206, 2, 2, 118, 142, 70}, {294, 207, 2, 3, 186, 140, 190}, {297, 119, 4, 1, 140, 160, 90},
                {298, 120, 2, 2, 118, 142, 70}, {297, 208, 4, 1, 140, 160, 90}, {298, 206, 2, 2, 118, 142, 70}, {301, 119, 4, 1, 140, 160, 90},
                {302, 117, 2, 2, 118, 142, 70}, {301, 208, 4, 1, 140, 160, 90}, {302, 209, 2, 2, 118, 142, 70}, {302, 207, 2, 3, 186, 140, 190},
                {305, 119, 4, 1, 140, 160, 90}, {306, 120, 2, 2, 118, 142, 70}, {305, 208, 4, 1, 140, 160, 90}, {306, 209, 2, 2, 118, 142, 70},
                {306, 207, 2, 3, 186, 140, 190}, {309, 119, 4, 1, 140, 160, 90}, {310, 120, 2, 2, 118, 142, 70}, {309, 208, 4, 1, 140, 160, 90},
                {310, 206, 2, 2, 118, 142, 70}, {313, 119, 4, 1, 140, 160, 90}, {314, 117, 2, 2, 118, 142, 70}, {314, 118, 2, 3, 186, 140, 190},
                {313, 208, 4, 1, 140, 160, 90}, {314, 206, 2, 2, 118, 142, 70}, {314, 207, 2, 3, 186, 140, 190}, {317, 119, 4, 1, 140, 160, 90},
                {318, 117, 2, 2, 118, 142, 70}, {317, 208, 4, 1, 140, 160, 90}, {318, 206, 2, 2, 118, 142, 70}, {321, 119, 4, 1, 140, 160, 90},
                {322, 120, 2, 2, 118, 142, 70}, {321, 208, 4, 1, 140, 160, 90}, {322, 209, 2, 2, 118, 142, 70}, {322, 207, 2, 3, 186, 140, 190},
                {325, 119, 4, 1, 140, 160, 90}, {326, 120, 2, 2, 118, 142, 70}, {325, 208, 4, 1, 140, 160, 90}, {326, 209, 2, 2, 118, 142, 70},
                {69, 119, 1, 4, 140, 160, 90}, {67, 120, 2, 2, 118, 142, 70}, {329, 119, 1, 4, 140, 160, 90}, {330, 120, 2, 2, 118, 142, 70},
                {330, 118, 2, 3, 186, 140, 190}, {69, 123, 1, 4, 140, 160, 90}, {67, 124, 2, 2, 118, 142, 70}, {329, 123, 1, 4, 140, 160, 90},
                {330, 124, 2, 2, 118, 142, 70}, {69, 127, 1, 4, 140, 160, 90}, {67, 128, 2, 2, 118, 142, 70}, {70, 126, 2, 3, 186, 140, 190},
                {329, 127, 1, 4, 140, 160, 90}, {330, 128, 2, 2, 118, 142, 70}, {69, 131, 1, 4, 140, 160, 90}, {70, 132, 2, 2, 118, 142, 70},
                {329, 131, 1, 4, 140, 160, 90}, {327, 132, 2, 2, 118, 142, 70}, {69, 135, 1, 4, 140, 160, 90}, {70, 136, 2, 2, 118, 142, 70},
                {70, 134, 2, 3, 186, 140, 190}, {329, 135, 1, 4, 140, 160, 90}, {330, 136, 2, 2, 118, 142, 70}, {69, 139, 1, 4, 140, 160, 90},
                {70, 140, 2, 2, 118, 142, 70}, {329, 139, 1, 4, 140, 160, 90}, {330, 140, 2, 2, 118, 142, 70}, {69, 143, 1, 4, 140, 160, 90},
                {67, 144, 2, 2, 118, 142, 70}, {329, 143, 1, 4, 140, 160, 90}, {330, 144, 2, 2, 118, 142, 70}, {69, 147, 1, 4, 140, 160, 90},
                {67, 148, 2, 2, 118, 142, 70}, {329, 147, 1, 4, 140, 160, 90}, {327, 148, 2, 2, 118, 142, 70}, {69, 151, 1, 4, 140, 160, 90},
                {67, 152, 2, 2, 118, 142, 70}, {329, 151, 1, 4, 140, 160, 90}, {330, 152, 2, 2, 118, 142, 70}, {69, 155, 1, 4, 140, 160, 90},
                {70, 156, 2, 2, 118, 142, 70}, {70, 154, 2, 3, 186, 140, 190}, {329, 155, 1, 4, 140, 160, 90}, {327, 156, 2, 2, 118, 142, 70},
                {69, 159, 1, 4, 140, 160, 90}, {70, 160, 2, 2, 118, 142, 70}, {329, 159, 1, 4, 140, 160, 90}, {330, 160, 2, 2, 118, 142, 70},
                {69, 163, 1, 4, 140, 160, 90}, {67, 164, 2, 2, 118, 142, 70}, {329, 163, 1, 4, 140, 160, 90}, {327, 164, 2, 2, 118, 142, 70},
                {69, 167, 1, 4, 140, 160, 90}, {67, 168, 2, 2, 118, 142, 70}, {329, 167, 1, 4, 140, 160, 90}, {327, 168, 2, 2, 118, 142, 70},
                {69, 171, 1, 4, 140, 160, 90}, {67, 172, 2, 2, 118, 142, 70}, {329, 171, 1, 4, 140, 160, 90}, {330, 172, 2, 2, 118, 142, 70},
                {330, 170, 2, 3, 186, 140, 190}, {69, 175, 1, 4, 140, 160, 90}, {67, 176, 2, 2, 118, 142, 70}, {329, 175, 1, 4, 140, 160, 90},
                {327, 176, 2, 2, 118, 142, 70}, {330, 174, 2, 3, 186, 140, 190}, {69, 179, 1, 4, 140, 160, 90}, {67, 180, 2, 2, 118, 142, 70},
                {329, 179, 1, 4, 140, 160, 90}, {330, 180, 2, 2, 118, 142, 70}, {69, 183, 1, 4, 140, 160, 90}, {67, 184, 2, 2, 118, 142, 70},
                {70, 182, 2, 3, 186, 140, 190}, {329, 183, 1, 4, 140, 160, 90}, {327, 184, 2, 2, 118, 142, 70}, {330, 182, 2, 3, 186, 140, 190},
                {69, 187, 1, 4, 140, 160, 90}, {67, 188, 2, 2, 118, 142, 70}, {329, 187, 1, 4, 140, 160, 90}, {327, 188, 2, 2, 118, 142, 70},
                {69, 191, 1, 4, 140, 160, 90}, {67, 192, 2, 2, 118, 142, 70}, {329, 191, 1, 4, 140, 160, 90}, {327, 192, 2, 2, 118, 142, 70},
                {69, 195, 1, 4, 140, 160, 90}, {67, 196, 2, 2, 118, 142, 70}, {329, 195, 1, 4, 140, 160, 90}, {330, 196, 2, 2, 118, 142, 70},
                {69, 199, 1, 4, 140, 160, 90}, {70, 200, 2, 2, 118, 142, 70}, {329, 199, 1, 4, 140, 160, 90}, {330, 200, 2, 2, 118, 142, 70},
                {69, 203, 1, 4, 140, 160, 90}, {70, 204, 2, 2, 118, 142, 70}, {329, 203, 1, 4, 140, 160, 90}, {330, 204, 2, 2, 118, 142, 70},
                {69, 207, 1, 4, 140, 160, 90}, {67, 208, 2, 2, 118, 142, 70}, {329, 207, 1, 4, 140, 160, 90}, {330, 208, 2, 2, 118, 142, 70},
                {330, 206, 2, 3, 186, 140, 190}, {52, 3, 4, 1, 140, 160, 90}, {53, 4, 2, 2, 118, 142, 70}, {52, 233, 4, 1, 140, 160, 90},
                {53, 231, 2, 2, 118, 142, 70}, {53, 232, 2, 3, 186, 140, 190}, {56, 3, 4, 1, 140, 160, 90}, {57, 4, 2, 2, 118, 142, 70},
                {56, 233, 4, 1, 140, 160, 90}, {57, 234, 2, 2, 118, 142, 70}, {60, 3, 4, 1, 140, 160, 90}, {61, 1, 2, 2, 118, 142, 70},
                {61, 2, 2, 3, 186, 140, 190}, {60, 233, 4, 1, 140, 160, 90}, {61, 231, 2, 2, 118, 142, 70}, {61, 232, 2, 3, 186, 140, 190},
                {64, 3, 4, 1, 140, 160, 90}, {65, 4, 2, 2, 118, 142, 70}, {64, 233, 4, 1, 140, 160, 90}, {65, 234, 2, 2, 118, 142, 70},
                {68, 3, 4, 1, 140, 160, 90}, {69, 4, 2, 2, 118, 142, 70}, {68, 233, 4, 1, 140, 160, 90}, {69, 234, 2, 2, 118, 142, 70},
                {72, 3, 4, 1, 140, 160, 90}, {73, 4, 2, 2, 118, 142, 70}, {73, 2, 2, 3, 186, 140, 190}, {72, 233, 4, 1, 140, 160, 90},
                {73, 234, 2, 2, 118, 142, 70}, {76, 3, 4, 1, 140, 160, 90}, {77, 1, 2, 2, 118, 142, 70}, {77, 2, 2, 3, 186, 140, 190},
                {76, 233, 4, 1, 140, 160, 90}, {77, 234, 2, 2, 118, 142, 70}, {80, 3, 4, 1, 140, 160, 90}, {81, 4, 2, 2, 118, 142, 70},
                {80, 233, 4, 1, 140, 160, 90}, {81, 231, 2, 2, 118, 142, 70}, {84, 3, 4, 1, 140, 160, 90}, {85, 4, 2, 2, 118, 142, 70},
                {84, 233, 4, 1, 140, 160, 90}, {85, 231, 2, 2, 118, 142, 70}, {88, 3, 4, 1, 140, 160, 90}, {89, 1, 2, 2, 118, 142, 70},
                {88, 233, 4, 1, 140, 160, 90}, {89, 231, 2, 2, 118, 142, 70}, {92, 3, 4, 1, 140, 160, 90}, {93, 4, 2, 2, 118, 142, 70},
                {92, 233, 4, 1, 140, 160, 90}, {93, 231, 2, 2, 118, 142, 70}, {96, 3, 4, 1, 140, 160, 90}, {97, 1, 2, 2, 118, 142, 70},
                {96, 233, 4, 1, 140, 160, 90}, {97, 231, 2, 2, 118, 142, 70}, {100, 3, 4, 1, 140, 160, 90}, {101, 4, 2, 2, 118, 142, 70},
                {100, 233, 4, 1, 140, 160, 90}, {101, 231, 2, 2, 118, 142, 70}, {104, 3, 4, 1, 140, 160, 90}, {105, 1, 2, 2, 118, 142, 70},
                {104, 233, 4, 1, 140, 160, 90}, {105, 231, 2, 2, 118, 142, 70}, {108, 3, 4, 1, 140, 160, 90}, {109, 4, 2, 2, 118, 142, 70},
                {109, 2, 2, 3, 186, 140, 190}, {108, 233, 4, 1, 140, 160, 90}, {109, 231, 2, 2, 118, 142, 70}, {112, 3, 4, 1, 140, 160, 90},
                {113, 4, 2, 2, 118, 142, 70}, {113, 2, 2, 3, 186, 140, 190}, {112, 233, 4, 1, 140, 160, 90}, {113, 231, 2, 2, 118, 142, 70},
                {113, 232, 2, 3, 186, 140, 190}, {116, 3, 4, 1, 140, 160, 90}, {117, 4, 2, 2, 118, 142, 70}, {116, 233, 4, 1, 140, 160, 90},
                {117, 234, 2, 2, 118, 142, 70}, {117, 232, 2, 3, 186, 140, 190}, {120, 3, 4, 1, 140, 160, 90}, {121, 4, 2, 2, 118, 142, 70},
                {120, 233, 4, 1, 140, 160, 90}, {121, 234, 2, 2, 118, 142, 70}, {121, 232, 2, 3, 186, 140, 190}, {124, 3, 4, 1, 140, 160, 90},
                {125, 4, 2, 2, 118, 142, 70}, {124, 233, 4, 1, 140, 160, 90}, {125, 234, 2, 2, 118, 142, 70}, {128, 3, 4, 1, 140, 160, 90},
                {129, 1, 2, 2, 118, 142, 70}, {128, 233, 4, 1, 140, 160, 90}, {129, 234, 2, 2, 118, 142, 70}, {132, 3, 4, 1, 140, 160, 90},
                {133, 4, 2, 2, 118, 142, 70}, {133, 2, 2, 3, 186, 140, 190}, {132, 233, 4, 1, 140, 160, 90}, {133, 234, 2, 2, 118, 142, 70},
                {133, 232, 2, 3, 186, 140, 190}, {136, 3, 4, 1, 140, 160, 90}, {137, 4, 2, 2, 118, 142, 70}, {137, 2, 2, 3, 186, 140, 190},
                {136, 233, 4, 1, 140, 160, 90}, {137, 234, 2, 2, 118, 142, 70}, {137, 232, 2, 3, 186, 140, 190}, {140, 3, 4, 1, 140, 160, 90},
                {141, 4, 2, 2, 118, 142, 70}, {140, 233, 4, 1, 140, 160, 90}, {141, 234, 2, 2, 118, 142, 70}, {144, 3, 4, 1, 140, 160, 90},
                {145, 4, 2, 2, 118, 142, 70}, {144, 233, 4, 1, 140, 160, 90}, {145, 234, 2, 2, 118, 142, 70}, {145, 232, 2, 3, 186, 140, 190},
                {148, 3, 4, 1, 140, 160, 90}, {149, 4, 2, 2, 118, 142, 70}, {148, 233, 4, 1, 140, 160, 90}, {149, 231, 2, 2, 118, 142, 70},
                {152, 3, 4, 1, 140, 160, 90}, {153, 4, 2, 2, 118, 142, 70}, {153, 2, 2, 3, 186, 140, 190}, {152, 233, 4, 1, 140, 160, 90},
                {153, 234, 2, 2, 118, 142, 70}, {156, 3, 4, 1, 140, 160, 90}, {157, 1, 2, 2, 118, 142, 70}, {156, 233, 4, 1, 140, 160, 90},
                {157, 231, 2, 2, 118, 142, 70}, {157, 232, 2, 3, 186, 140, 190}, {160, 3, 4, 1, 140, 160, 90}, {161, 4, 2, 2, 118, 142, 70},
                {161, 2, 2, 3, 186, 140, 190}, {160, 233, 4, 1, 140, 160, 90}, {161, 231, 2, 2, 118, 142, 70}, {164, 3, 4, 1, 140, 160, 90},
                {165, 4, 2, 2, 118, 142, 70}, {164, 233, 4, 1, 140, 160, 90}, {165, 231, 2, 2, 118, 142, 70}, {168, 3, 4, 1, 140, 160, 90},
                {169, 4, 2, 2, 118, 142, 70}, {168, 233, 4, 1, 140, 160, 90}, {169, 231, 2, 2, 118, 142, 70}, {169, 232, 2, 3, 186, 140, 190},
                {172, 3, 4, 1, 140, 160, 90}, {173, 1, 2, 2, 118, 142, 70}, {172, 233, 4, 1, 140, 160, 90}, {173, 234, 2, 2, 118, 142, 70},
                {176, 3, 4, 1, 140, 160, 90}, {177, 4, 2, 2, 118, 142, 70}, {176, 233, 4, 1, 140, 160, 90}, {177, 231, 2, 2, 118, 142, 70},
                {180, 3, 4, 1, 140, 160, 90}, {181, 1, 2, 2, 118, 142, 70}, {180, 233, 4, 1, 140, 160, 90}, {181, 234, 2, 2, 118, 142, 70},
                {184, 3, 4, 1, 140, 160, 90}, {185, 4, 2, 2, 118, 142, 70}, {184, 233, 4, 1, 140, 160, 90}, {185, 234, 2, 2, 118, 142, 70},
                {188, 3, 4, 1, 140, 160, 90}, {189, 1, 2, 2, 118, 142, 70}, {188, 233, 4, 1, 140, 160, 90}, {189, 231, 2, 2, 118, 142, 70},
                {189, 232, 2, 3, 186, 140, 190}, {192, 3, 4, 1, 140, 160, 90}, {193, 1, 2, 2, 118, 142, 70}, {192, 233, 4, 1, 140, 160, 90},
                {193, 231, 2, 2, 118, 142, 70}, {196, 3, 4, 1, 140, 160, 90}, {197, 1, 2, 2, 118, 142, 70}, {196, 233, 4, 1, 140, 160, 90},
                {197, 234, 2, 2, 118, 142, 70}, {200, 3, 4, 1, 140, 160, 90}, {201, 1, 2, 2, 118, 142, 70}, {200, 233, 4, 1, 140, 160, 90},
                {201, 231, 2, 2, 118, 142, 70}, {204, 3, 4, 1, 140, 160, 90}, {205, 1, 2, 2, 118, 142, 70}, {204, 233, 4, 1, 140, 160, 90},
                {205, 231, 2, 2, 118, 142, 70}, {208, 3, 4, 1, 140, 160, 90}, {209, 1, 2, 2, 118, 142, 70}, {208, 233, 4, 1, 140, 160, 90},
                {209, 234, 2, 2, 118, 142, 70}, {212, 3, 4, 1, 140, 160, 90}, {213, 1, 2, 2, 118, 142, 70}, {212, 233, 4, 1, 140, 160, 90},
                {213, 234, 2, 2, 118, 142, 70}, {216, 3, 4, 1, 140, 160, 90}, {217, 4, 2, 2, 118, 142, 70}, {216, 233, 4, 1, 140, 160, 90},
                {217, 234, 2, 2, 118, 142, 70}, {220, 3, 4, 1, 140, 160, 90}, {221, 4, 2, 2, 118, 142, 70}, {220, 233, 4, 1, 140, 160, 90},
                {221, 234, 2, 2, 118, 142, 70}, {221, 232, 2, 3, 186, 140, 190}, {224, 3, 4, 1, 140, 160, 90}, {225, 1, 2, 2, 118, 142, 70},
                {224, 233, 4, 1, 140, 160, 90}, {225, 231, 2, 2, 118, 142, 70}, {225, 232, 2, 3, 186, 140, 190}, {228, 3, 4, 1, 140, 160, 90},
                {229, 1, 2, 2, 118, 142, 70}, {228, 233, 4, 1, 140, 160, 90}, {229, 234, 2, 2, 118, 142, 70}, {232, 3, 4, 1, 140, 160, 90},
                {233, 1, 2, 2, 118, 142, 70}, {233, 2, 2, 3, 186, 140, 190}, {232, 233, 4, 1, 140, 160, 90}, {233, 234, 2, 2, 118, 142, 70},
                {233, 232, 2, 3, 186, 140, 190}, {236, 3, 4, 1, 140, 160, 90}, {237, 4, 2, 2, 118, 142, 70}, {236, 233, 4, 1, 140, 160, 90},
                {237, 231, 2, 2, 118, 142, 70}, {237, 232, 2, 3, 186, 140, 190}, {240, 3, 4, 1, 140, 160, 90}, {241, 1, 2, 2, 118, 142, 70},
                {240, 233, 4, 1, 140, 160, 90}, {241, 231, 2, 2, 118, 142, 70}, {241, 232, 2, 3, 186, 140, 190}, {244, 3, 4, 1, 140, 160, 90},
                {245, 1, 2, 2, 118, 142, 70}, {244, 233, 4, 1, 140, 160, 90}, {245, 234, 2, 2, 118, 142, 70}, {248, 3, 4, 1, 140, 160, 90},
                {249, 4, 2, 2, 118, 142, 70}, {248, 233, 4, 1, 140, 160, 90}, {249, 234, 2, 2, 118, 142, 70}, {252, 3, 4, 1, 140, 160, 90},
                {253, 1, 2, 2, 118, 142, 70}, {253, 2, 2, 3, 186, 140, 190}, {252, 233, 4, 1, 140, 160, 90}, {253, 231, 2, 2, 118, 142, 70},
                {256, 3, 4, 1, 140, 160, 90}, {257, 4, 2, 2, 118, 142, 70}, {256, 233, 4, 1, 140, 160, 90}, {257, 231, 2, 2, 118, 142, 70},
                {260, 3, 4, 1, 140, 160, 90}, {261, 1, 2, 2, 118, 142, 70}, {260, 233, 4, 1, 140, 160, 90}, {261, 231, 2, 2, 118, 142, 70},
                {264, 3, 4, 1, 140, 160, 90}, {265, 1, 2, 2, 118, 142, 70}, {264, 233, 4, 1, 140, 160, 90}, {265, 234, 2, 2, 118, 142, 70},
                {265, 232, 2, 3, 186, 140, 190}, {268, 3, 4, 1, 140, 160, 90}, {269, 1, 2, 2, 118, 142, 70}, {268, 233, 4, 1, 140, 160, 90},
                {269, 234, 2, 2, 118, 142, 70}, {272, 3, 4, 1, 140, 160, 90}, {273, 1, 2, 2, 118, 142, 70}, {272, 233, 4, 1, 140, 160, 90},
                {273, 234, 2, 2, 118, 142, 70}, {276, 3, 4, 1, 140, 160, 90}, {277, 4, 2, 2, 118, 142, 70}, {276, 233, 4, 1, 140, 160, 90},
                {277, 234, 2, 2, 118, 142, 70}, {280, 3, 4, 1, 140, 160, 90}, {281, 4, 2, 2, 118, 142, 70}, {280, 233, 4, 1, 140, 160, 90},
                {281, 234, 2, 2, 118, 142, 70}, {284, 3, 4, 1, 140, 160, 90}, {285, 4, 2, 2, 118, 142, 70}, {284, 233, 4, 1, 140, 160, 90},
                {285, 234, 2, 2, 118, 142, 70}, {288, 3, 4, 1, 140, 160, 90}, {289, 4, 2, 2, 118, 142, 70}, {288, 233, 4, 1, 140, 160, 90},
                {289, 231, 2, 2, 118, 142, 70}, {292, 3, 4, 1, 140, 160, 90}, {293, 1, 2, 2, 118, 142, 70}, {292, 233, 4, 1, 140, 160, 90},
                {293, 234, 2, 2, 118, 142, 70}, {293, 232, 2, 3, 186, 140, 190}, {296, 3, 4, 1, 140, 160, 90}, {297, 4, 2, 2, 118, 142, 70},
                {296, 233, 4, 1, 140, 160, 90}, {297, 231, 2, 2, 118, 142, 70}, {300, 3, 4, 1, 140, 160, 90}, {301, 1, 2, 2, 118, 142, 70},
                {300, 233, 4, 1, 140, 160, 90}, {301, 231, 2, 2, 118, 142, 70}, {304, 3, 4, 1, 140, 160, 90}, {305, 1, 2, 2, 118, 142, 70},
                {305, 2, 2, 3, 186, 140, 190}, {304, 233, 4, 1, 140, 160, 90}, {305, 231, 2, 2, 118, 142, 70}, {308, 3, 4, 1, 140, 160, 90},
                {309, 1, 2, 2, 118, 142, 70}, {309, 2, 2, 3, 186, 140, 190}, {308, 233, 4, 1, 140, 160, 90}, {309, 231, 2, 2, 118, 142, 70},
                {312, 3, 4, 1, 140, 160, 90}, {313, 4, 2, 2, 118, 142, 70}, {312, 233, 4, 1, 140, 160, 90}, {313, 231, 2, 2, 118, 142, 70},
                {316, 3, 4, 1, 140, 160, 90}, {317, 1, 2, 2, 118, 142, 70}, {316, 233, 4, 1, 140, 160, 90}, {317, 231, 2, 2, 118, 142, 70},
                {320, 3, 4, 1, 140, 160, 90}, {321, 1, 2, 2, 118, 142, 70}, {320, 233, 4, 1, 140, 160, 90}, {321, 234, 2, 2, 118, 142, 70},
                {324, 3, 4, 1, 140, 160, 90}, {325, 1, 2, 2, 118, 142, 70}, {324, 233, 4, 1, 140, 160, 90}, {325, 231, 2, 2, 118, 142, 70},
                {328, 3, 4, 1, 140, 160, 90}, {329, 1, 2, 2, 118, 142, 70}, {328, 233, 4, 1, 140, 160, 90}, {329, 234, 2, 2, 118, 142, 70},
                {332, 3, 4, 1, 140, 160, 90}, {333, 4, 2, 2, 118, 142, 70}, {332, 233, 4, 1, 140, 160, 90}, {333, 234, 2, 2, 118, 142, 70},
                {336, 3, 4, 1, 140, 160, 90}, {337, 4, 2, 2, 118, 142, 70}, {337, 2, 2, 3, 186, 140, 190}, {336, 233, 4, 1, 140, 160, 90},
                {337, 234, 2, 2, 118, 142, 70}, {340, 3, 4, 1, 140, 160, 90}, {341, 4, 2, 2, 118, 142, 70}, {340, 233, 4, 1, 140, 160, 90},
                {341, 231, 2, 2, 118, 142, 70}, {344, 3, 4, 1, 140, 160, 90}, {345, 1, 2, 2, 118, 142, 70}, {344, 233, 4, 1, 140, 160, 90},
                {345, 231, 2, 2, 118, 142, 70}, {345, 232, 2, 3, 186, 140, 190}, {52, 3, 1, 4, 140, 160, 90}, {50, 4, 2, 2, 118, 142, 70},
                {53, 2, 2, 3, 186, 140, 190}, {345, 3, 1, 4, 140, 160, 90}, {343, 4, 2, 2, 118, 142, 70}, {52, 7, 1, 4, 140, 160, 90},
                {50, 8, 2, 2, 118, 142, 70}, {345, 7, 1, 4, 140, 160, 90}, {346, 8, 2, 2, 118, 142, 70}, {52, 11, 1, 4, 140, 160, 90},
                {53, 12, 2, 2, 118, 142, 70}, {345, 11, 1, 4, 140, 160, 90}, {346, 12, 2, 2, 118, 142, 70}, {52, 15, 1, 4, 140, 160, 90},
                {50, 16, 2, 2, 118, 142, 70}, {345, 15, 1, 4, 140, 160, 90}, {346, 16, 2, 2, 118, 142, 70}, {346, 14, 2, 3, 186, 140, 190},
                {52, 19, 1, 4, 140, 160, 90}, {53, 20, 2, 2, 118, 142, 70}, {345, 19, 1, 4, 140, 160, 90}, {346, 20, 2, 2, 118, 142, 70},
                {346, 18, 2, 3, 186, 140, 190}, {52, 23, 1, 4, 140, 160, 90}, {53, 24, 2, 2, 118, 142, 70}, {345, 23, 1, 4, 140, 160, 90},
                {346, 24, 2, 2, 118, 142, 70}, {346, 22, 2, 3, 186, 140, 190}, {52, 27, 1, 4, 140, 160, 90}, {53, 28, 2, 2, 118, 142, 70},
                {345, 27, 1, 4, 140, 160, 90}, {346, 28, 2, 2, 118, 142, 70}, {52, 31, 1, 4, 140, 160, 90}, {53, 32, 2, 2, 118, 142, 70},
                {345, 31, 1, 4, 140, 160, 90}, {346, 32, 2, 2, 118, 142, 70}, {52, 35, 1, 4, 140, 160, 90}, {53, 36, 2, 2, 118, 142, 70},
                {345, 35, 1, 4, 140, 160, 90}, {343, 36, 2, 2, 118, 142, 70}, {52, 39, 1, 4, 140, 160, 90}, {53, 40, 2, 2, 118, 142, 70},
                {345, 39, 1, 4, 140, 160, 90}, {343, 40, 2, 2, 118, 142, 70}, {346, 38, 2, 3, 186, 140, 190}, {52, 43, 1, 4, 140, 160, 90},
                {50, 44, 2, 2, 118, 142, 70}, {345, 43, 1, 4, 140, 160, 90}, {343, 44, 2, 2, 118, 142, 70}, {52, 47, 1, 4, 140, 160, 90},
                {50, 48, 2, 2, 118, 142, 70}, {345, 47, 1, 4, 140, 160, 90}, {343, 48, 2, 2, 118, 142, 70}, {52, 51, 1, 4, 140, 160, 90},
                {50, 52, 2, 2, 118, 142, 70}, {345, 51, 1, 4, 140, 160, 90}, {346, 52, 2, 2, 118, 142, 70}, {52, 55, 1, 4, 140, 160, 90},
                {50, 56, 2, 2, 118, 142, 70}, {53, 54, 2, 3, 186, 140, 190}, {345, 55, 1, 4, 140, 160, 90}, {346, 56, 2, 2, 118, 142, 70},
                {52, 59, 1, 4, 140, 160, 90}, {50, 60, 2, 2, 118, 142, 70}, {345, 59, 1, 4, 140, 160, 90}, {346, 60, 2, 2, 118, 142, 70},
                {346, 58, 2, 3, 186, 140, 190}, {52, 63, 1, 4, 140, 160, 90}, {50, 64, 2, 2, 118, 142, 70}, {345, 63, 1, 4, 140, 160, 90},
                {343, 64, 2, 2, 118, 142, 70}, {52, 67, 1, 4, 140, 160, 90}, {50, 68, 2, 2, 118, 142, 70}, {345, 67, 1, 4, 140, 160, 90},
                {343, 68, 2, 2, 118, 142, 70}, {52, 71, 1, 4, 140, 160, 90}, {50, 72, 2, 2, 118, 142, 70}, {53, 70, 2, 3, 186, 140, 190},
                {345, 71, 1, 4, 140, 160, 90}, {346, 72, 2, 2, 118, 142, 70}, {52, 75, 1, 4, 140, 160, 90}, {50, 76, 2, 2, 118, 142, 70},
                {345, 75, 1, 4, 140, 160, 90}, {346, 76, 2, 2, 118, 142, 70}, {52, 79, 1, 4, 140, 160, 90}, {53, 80, 2, 2, 118, 142, 70},
                {345, 79, 1, 4, 140, 160, 90}, {343, 80, 2, 2, 118, 142, 70}, {52, 83, 1, 4, 140, 160, 90}, {50, 84, 2, 2, 118, 142, 70},
                {53, 82, 2, 3, 186, 140, 190}, {345, 83, 1, 4, 140, 160, 90}, {343, 84, 2, 2, 118, 142, 70}, {52, 87, 1, 4, 140, 160, 90},
                {50, 88, 2, 2, 118, 142, 70}, {345, 87, 1, 4, 140, 160, 90}, {346, 88, 2, 2, 118, 142, 70}, {346, 86, 2, 3, 186, 140, 190},
                {52, 91, 1, 4, 140, 160, 90}, {53, 92, 2, 2, 118, 142, 70}, {345, 91, 1, 4, 140, 160, 90}, {343, 92, 2, 2, 118, 142, 70},
                {52, 95, 1, 4, 140, 160, 90}, {53, 96, 2, 2, 118, 142, 70}, {345, 95, 1, 4, 140, 160, 90}, {346, 96, 2, 2, 118, 142, 70},
                {52, 99, 1, 4, 140, 160, 90}, {53, 100, 2, 2, 118, 142, 70}, {345, 99, 1, 4, 140, 160, 90}, {346, 100, 2, 2, 118, 142, 70},
                {52, 103, 1, 4, 140, 160, 90}, {50, 104, 2, 2, 118, 142, 70}, {53, 102, 2, 3, 186, 140, 190}, {345, 103, 1, 4, 140, 160, 90},
                {343, 104, 2, 2, 118, 142, 70}, {52, 107, 1, 4, 140, 160, 90}, {50, 108, 2, 2, 118, 142, 70}, {345, 107, 1, 4, 140, 160, 90},
                {343, 108, 2, 2, 118, 142, 70}, {52, 111, 1, 4, 140, 160, 90}, {50, 112, 2, 2, 118, 142, 70}, {345, 111, 1, 4, 140, 160, 90},
                {346, 112, 2, 2, 118, 142, 70}, {52, 115, 1, 4, 140, 160, 90}, {50, 116, 2, 2, 118, 142, 70}, {345, 115, 1, 4, 140, 160, 90},
                {343, 116, 2, 2, 118, 142, 70}, {52, 119, 1, 4, 140, 160, 90}, {50, 120, 2, 2, 118, 142, 70}, {345, 119, 1, 4, 140, 160, 90},
                {346, 120, 2, 2, 118, 142, 70}, {52, 123, 1, 4, 140, 160, 90}, {53, 124, 2, 2, 118, 142, 70}, {345, 123, 1, 4, 140, 160, 90},
                {343, 124, 2, 2, 118, 142, 70}, {52, 127, 1, 4, 140, 160, 90}, {50, 128, 2, 2, 118, 142, 70}, {345, 127, 1, 4, 140, 160, 90},
                {346, 128, 2, 2, 118, 142, 70}, {52, 131, 1, 4, 140, 160, 90}, {53, 132, 2, 2, 118, 142, 70}, {345, 131, 1, 4, 140, 160, 90},
                {343, 132, 2, 2, 118, 142, 70}, {52, 135, 1, 4, 140, 160, 90}, {53, 136, 2, 2, 118, 142, 70}, {345, 135, 1, 4, 140, 160, 90},
                {346, 136, 2, 2, 118, 142, 70}, {52, 139, 1, 4, 140, 160, 90}, {50, 140, 2, 2, 118, 142, 70}, {345, 139, 1, 4, 140, 160, 90},
                {343, 140, 2, 2, 118, 142, 70}, {52, 143, 1, 4, 140, 160, 90}, {50, 144, 2, 2, 118, 142, 70}, {53, 142, 2, 3, 186, 140, 190},
                {345, 143, 1, 4, 140, 160, 90}, {343, 144, 2, 2, 118, 142, 70}, {52, 147, 1, 4, 140, 160, 90}, {50, 148, 2, 2, 118, 142, 70},
                {345, 147, 1, 4, 140, 160, 90}, {343, 148, 2, 2, 118, 142, 70}, {52, 151, 1, 4, 140, 160, 90}, {50, 152, 2, 2, 118, 142, 70},
                {345, 151, 1, 4, 140, 160, 90}, {346, 152, 2, 2, 118, 142, 70}, {346, 150, 2, 3, 186, 140, 190}, {52, 155, 1, 4, 140, 160, 90},
                {53, 156, 2, 2, 118, 142, 70}, {345, 155, 1, 4, 140, 160, 90}, {346, 156, 2, 2, 118, 142, 70}, {346, 154, 2, 3, 186, 140, 190},
                {52, 159, 1, 4, 140, 160, 90}, {53, 160, 2, 2, 118, 142, 70}, {345, 159, 1, 4, 140, 160, 90}, {346, 160, 2, 2, 118, 142, 70},
                {52, 163, 1, 4, 140, 160, 90}, {50, 164, 2, 2, 118, 142, 70}, {53, 162, 2, 3, 186, 140, 190}, {345, 163, 1, 4, 140, 160, 90},
                {346, 164, 2, 2, 118, 142, 70}, {52, 167, 1, 4, 140, 160, 90}, {53, 168, 2, 2, 118, 142, 70}, {345, 167, 1, 4, 140, 160, 90},
                {346, 168, 2, 2, 118, 142, 70}, {52, 171, 1, 4, 140, 160, 90}, {53, 172, 2, 2, 118, 142, 70}, {345, 171, 1, 4, 140, 160, 90},
                {343, 172, 2, 2, 118, 142, 70}, {52, 175, 1, 4, 140, 160, 90}, {53, 176, 2, 2, 118, 142, 70}, {345, 175, 1, 4, 140, 160, 90},
                {346, 176, 2, 2, 118, 142, 70}, {52, 179, 1, 4, 140, 160, 90}, {53, 180, 2, 2, 118, 142, 70}, {345, 179, 1, 4, 140, 160, 90},
                {346, 180, 2, 2, 118, 142, 70}, {52, 183, 1, 4, 140, 160, 90}, {50, 184, 2, 2, 118, 142, 70}, {53, 182, 2, 3, 186, 140, 190},
                {345, 183, 1, 4, 140, 160, 90}, {343, 184, 2, 2, 118, 142, 70}, {52, 187, 1, 4, 140, 160, 90}, {50, 188, 2, 2, 118, 142, 70},
                {345, 187, 1, 4, 140, 160, 90}, {343, 188, 2, 2, 118, 142, 70}, {52, 191, 1, 4, 140, 160, 90}, {53, 192, 2, 2, 118, 142, 70},
                {345, 191, 1, 4, 140, 160, 90}, {346, 192, 2, 2, 118, 142, 70}, {52, 195, 1, 4, 140, 160, 90}, {50, 196, 2, 2, 118, 142, 70},
                {345, 195, 1, 4, 140, 160, 90}, {343, 196, 2, 2, 118, 142, 70}, {346, 194, 2, 3, 186, 140, 190}, {52, 199, 1, 4, 140, 160, 90},
                {53, 200, 2, 2, 118, 142, 70}, {345, 199, 1, 4, 140, 160, 90}, {343, 200, 2, 2, 118, 142, 70}, {52, 203, 1, 4, 140, 160, 90},
                {50, 204, 2, 2, 118, 142, 70}, {345, 203, 1, 4, 140, 160, 90}, {346, 204, 2, 2, 118, 142, 70}, {52, 207, 1, 4, 140, 160, 90},
                {53, 208, 2, 2, 118, 142, 70}, {345, 207, 1, 4, 140, 160, 90}, {346, 208, 2, 2, 118, 142, 70}, {52, 211, 1, 4, 140, 160, 90},
                {50, 212, 2, 2, 118, 142, 70}, {345, 211, 1, 4, 140, 160, 90}, {343, 212, 2, 2, 118, 142, 70}, {52, 215, 1, 4, 140, 160, 90},
                {50, 216, 2, 2, 118, 142, 70}, {345, 215, 1, 4, 140, 160, 90}, {346, 216, 2, 2, 118, 142, 70}, {52, 219, 1, 4, 140, 160, 90},
                {53, 220, 2, 2, 118, 142, 70}, {345, 219, 1, 4, 140, 160, 90}, {346, 220, 2, 2, 118, 142, 70}, {346, 218, 2, 3, 186, 140, 190},
                {52, 223, 1, 4, 140, 160, 90}, {50, 224, 2, 2, 118, 142, 70}, {53, 222, 2, 3, 186, 140, 190}, {345, 223, 1, 4, 140, 160, 90},
                {343, 224, 2, 2, 118, 142, 70}, {52, 227, 1, 4, 140, 160, 90}, {53, 228, 2, 2, 118, 142, 70}, {345, 227, 1, 4, 140, 160, 90},
                {346, 228, 2, 2, 118, 142, 70}, {52, 231, 1, 4, 140, 160, 90}, {50, 232, 2, 2, 118, 142, 70}, {345, 231, 1, 4, 140, 160, 90},
                {343, 232, 2, 2, 118, 142, 70}, {298, 93, 1, 15, 112, 140, 72}, {296, 93, 3, 3, 204, 162, 208}, {298, 96, 3, 3, 204, 162, 208},
                {296, 99, 3, 3, 204, 162, 208}, {298, 102, 3, 3, 204, 162, 208}, {296, 104, 4, 2, 118, 142, 70}, {302, 82, 1, 26, 112, 140, 72},
                {300, 82, 3, 3, 204, 162, 208}, {302, 85, 3, 3, 204, 162, 208}, {300, 88, 3, 3, 204, 162, 208}, {302, 91, 3, 3, 178, 128, 184},
                {300, 104, 4, 2, 118, 142, 70}, {308, 89, 1, 19, 112, 140, 72}, {306, 89, 3, 3, 178, 128, 184}, {308, 92, 3, 3, 178, 128, 184},
                {306, 95, 3, 3, 204, 162, 208}, {308, 98, 3, 3, 204, 162, 208}, {306, 104, 4, 2, 118, 142, 70}, {311, 81, 1, 27, 112, 140, 72},
                {309, 81, 3, 3, 204, 162, 208}, {311, 84, 3, 3, 204, 162, 208}, {309, 87, 3, 3, 178, 128, 184}, {311, 90, 3, 3, 204, 162, 208},
                {309, 104, 4, 2, 118, 142, 70}, {318, 85, 1, 23, 112, 140, 72}, {316, 85, 3, 3, 178, 128, 184}, {318, 88, 3, 3, 204, 162, 208},
                {316, 91, 3, 3, 178, 128, 184}, {318, 94, 3, 3, 204, 162, 208}, {316, 104, 4, 2, 118, 142, 70}, {323, 82, 1, 26, 112, 140, 72},
                {321, 82, 3, 3, 204, 162, 208}, {323, 85, 3, 3, 178, 128, 184}, {321, 88, 3, 3, 204, 162, 208}, {323, 91, 3, 3, 178, 128, 184},
                {321, 104, 4, 2, 118, 142, 70}, {327, 94, 1, 14, 112, 140, 72}, {325, 94, 3, 3, 204, 162, 208}, {327, 97, 3, 3, 204, 162, 208},
                {325, 100, 3, 3, 178, 128, 184}, {327, 103, 3, 3, 204, 162, 208}, {325, 104, 4, 2, 118, 142, 70}, {56, 223, 1, 12, 112, 140, 72},
                {54, 223, 3, 3, 204, 162, 208}, {56, 226, 3, 3, 204, 162, 208}, {54, 229, 3, 3, 204, 162, 208}, {56, 232, 3, 3, 178, 128, 184},
                {54, 231, 4, 2, 118, 142, 70}, {61, 222, 1, 13, 112, 140, 72}, {59, 222, 3, 3, 178, 128, 184}, {61, 225, 3, 3, 204, 162, 208},
                {59, 228, 3, 3, 204, 162, 208}, {61, 231, 3, 3, 204, 162, 208}, {59, 231, 4, 2, 118, 142, 70}, {67, 221, 1, 14, 112, 140, 72},
                {65, 221, 3, 3, 178, 128, 184}, {67, 224, 3, 3, 178, 128, 184}, {65, 227, 3, 3, 204, 162, 208}, {67, 230, 3, 3, 204, 162, 208},
                {65, 231, 4, 2, 118, 142, 70}, {71, 224, 1, 11, 112, 140, 72}, {69, 224, 3, 3, 204, 162, 208}, {71, 227, 3, 3, 178, 128, 184},
                {69, 230, 3, 3, 178, 128, 184}, {71, 233, 3, 3, 178, 128, 184}, {69, 231, 4, 2, 118, 142, 70}, {330, 217, 1, 18, 112, 140, 72},
                {328, 217, 3, 3, 178, 128, 184}, {330, 220, 3, 3, 178, 128, 184}, {328, 223, 3, 3, 178, 128, 184}, {330, 226, 3, 3, 204, 162, 208},
                {328, 231, 4, 2, 118, 142, 70}, {335, 224, 1, 11, 112, 140, 72}, {333, 224, 3, 3, 204, 162, 208}, {335, 227, 3, 3, 204, 162, 208},
                {333, 230, 3, 3, 204, 162, 208}, {335, 233, 3, 3, 204, 162, 208}, {333, 231, 4, 2, 118, 142, 70}, {339, 221, 1, 14, 112, 140, 72},
                {337, 221, 3, 3, 178, 128, 184}, {339, 224, 3, 3, 178, 128, 184}, {337, 227, 3, 3, 178, 128, 184}, {339, 230, 3, 3, 204, 162, 208},
                {337, 231, 4, 2, 118, 142, 70}, {343, 223, 1, 12, 112, 140, 72}, {341, 223, 3, 3, 178, 128, 184}, {343, 226, 3, 3, 178, 128, 184},
                {341, 229, 3, 3, 204, 162, 208}, {343, 232, 3, 3, 204, 162, 208}, {341, 231, 4, 2, 118, 142, 70}};
            auto box = [](float x, float y, float w, float h, u32 color) { C2D_DrawRectSolid(x, y, 0, w, h, color); };
            auto say = [&](const char *str, float x, float y, float size, u32 color) {
                C2D_Text t;
                C2D_TextBufClear(tb);
                C2D_TextParse(&t, tb, str);
                C2D_DrawText(&t, C2D_WithColor, x, y, 0, size, size, color);
            };
            const u32 rim = C2D_Color32(96, 66, 62, 255), edge = C2D_Color32(190, 160, 142, 255),
                      fill = C2D_Color32(234, 216, 198, 255), cream = C2D_Color32(255, 250, 240, 255);
            auto slot = [&](float x, float y, float size, bool on) { // a soft cream slot
                box(x, y, size, size, on ? C2D_Color32(150, 100, 150, 255) : edge);
                box(x + 2, y + 2, size - 3, size - 3, cream);
                box(x + 2, y + 2, size - 4, size - 4, on ? C2D_Color32(226, 204, 224, 255) : fill);
            };
            auto art = [&](int item, float x, float y, float px) { // an item's pixel picture
                for (int i = 0; i < 256; i++) {
                    if (item == 13 && cocoOn()) {
                        if (coSword[i] >> 24 > 40) box(x + i % 16 * px, y + i / 16 * px, px, px, coSword[i]);
                        continue;
                    }
                    char c = itemArt[item][i / 16][i % 16];
                    if (c == '.') continue;
                    bool dk = c >= 'A' && c <= 'Z';
                    const u8 *col = itemColor(item, c - (dk ? 'A' : 'a'));
                    int d = dk ? 42 : 100;
                    box(x + (i % 16) * px, y + (i / 16) * px, px, px, C2D_Color32(col[0] * d / 100, col[1] * d / 100, col[2] * d / 100, 255));
                }
            };
            auto count = [&](int n, float x, float y) {
                char num[12];
                snprintf(num, sizeof(num), "%d", n);
                say(num, x + 1, y + 1, 0.36f, rim);
                say(num, x, y, 0.36f, cream);
            };
            box(48, 0, 304, 240, edge);
            box(50, 2, 300, 236, C2D_Color32(250, 245, 238, 255));
            for (int i = 0; i < 4; i++) { // your armor: helmet, chest, legs, boots
                slot(60, 14 + i * 26, 25, false);
                drawArmor(i, armorTier(gear[1], i), 64.5f, 18.5f + i * 26, 2);
            }
            box(92, 14, 78, 103, rim);
            box(94, 16, 74, 99, C2D_Color32(134, 104, 106, 255));
            drawMySkin(131, 21, 1.0f);

            say("Crafting", 232, 13, 0.55f, rim);
            const int mats[4] = {have[WOOD], have[PLANK], sticks, wheat};
            for (int i = 0; i < 4; i++) {
                float x = 200 + (i % 2) * 28, y = 36 + (i / 2) * 28;
                slot(x, y, 27, false);
                if (!mats[i]) continue;
                if (i < 2) cube(x + 1, y, rgb[i ? PLANK : WOOD]);
                else if (i == 2) art(2, x + 6, y + 6, 1);
                else box(x + 8, y + 5, 10, 16, C2D_Color32(226, 188, 80, 255));
                count(mats[i], x + 4, y + 15);
            }
            box(262, 62, 18, 6, C2D_Color32(214, 190, 170, 255)); // arrow to what you hold
            C2D_DrawTriangle(280, 56, C2D_Color32(214, 190, 170, 255), 292, 65, C2D_Color32(214, 190, 170, 255), 280, 74, C2D_Color32(214, 190, 170, 255), 0);
            slot(300, 50, 31, true);
            if (hand >= SWEET_HAND) sweetIcon(hand - SWEET_HAND, 303, 53);
            else if (hand >= 0) art(hand, 303, 53, 1.5f);
            else if (pick != WATER && (creative || have[pick])) isNewBlock(pick) ? drawIcon(pick, 303, 52) : cube(303, 52, rgb[pick]);
            if (!creative)
                for (int i = 0; i < 10; i++) { // little hearts and strawberries
                    float x = 200 + i * 9;
                    u32 heart = health > i * 2 ? C2D_Color32(255, 90, 125, 255) : rim;
                    box(x, 95, 3, 3, heart); box(x + 4, 95, 3, 3, heart); box(x, 97, 7, 3, heart); box(x + 1, 100, 5, 2, heart); box(x + 3, 102, 1, 2, heart);
                    u32 berry = hunger > i * 2 ? C2D_Color32(240, 80, 90, 255) : rim;
                    box(x + 1, 106, 5, 2, C2D_Color32(110, 180, 80, 255)); box(x, 108, 7, 4, berry); box(x + 2, 112, 3, 2, berry);
                }

            // everything you carry, 9 x 3
            struct Has { int block, item, n; } bag[27];
            int used = 0;
            auto put = [&](int block, int item, int n) {
                if (used < 27 && n > 0) bag[used++] = {block, item, n};
            };
            const int foods[10] = {cookedFish, bread, bakedPotato, baked, apples, veg[3], veg[2], veg[0], veg[1], fish};
            const int tools[3] = {pickaxe, hoe, sticks};
            if (!creative) {
                for (int i = 0; i < 3; i++) put(0, i, tools[i]);
                for (int i = 0; i < 10; i++) put(0, 3 + i, foods[i]);
            }
            for (int t = GRASS; t < TYPES; t++)
                if (placeable(t)) put(t, -1, have[t]);
            for (int k = 0; k < 27; k++) {
                float x = 74 + (k % 9) * 28, y = 124 + (k / 9) * 28;
                slot(x, y, 27, false);
                if (k >= used) continue;
                if (bag[k].block) isNewBlock(bag[k].block) ? drawIcon(bag[k].block, x + 1, y) : cube(x + 1, y, rgb[bag[k].block]);
                else art(bag[k].item, x + 1, y + 1, 1.5f);
                if (!creative) count(bag[k].n, x + 3, y + 15);
            }
            for (int k = 0; k < 9; k++) { // your hotbar
                int type = creative ? GRASS + barStart + k : barStart + k < barN ? bar[barStart + k] : AIR;
                float x = 74 + k * 28;
                const bool chosen = hand < 0 && type != AIR && type == pick;
                slot(x, 209, 27, chosen);
                if (cocoOn()) box(x + 2, 211, 23, 23, C2D_Color32(190, 244, 236, 255));
                if (type != AIR && have[type]) isNewBlock(type) ? drawIcon(type, x + 1, 210) : cube(x + 1, 209, rgb[type]);
                else if (!cocoOn()) { // an empty slot grows a tulip
                    const u32 stem = C2D_Color32(96, 150, 70, 255),
                              bud = k % 3 == 0 ? C2D_Color32(214, 180, 230, 255) : k % 3 == 1 ? C2D_Color32(220, 60, 60, 255) : C2D_Color32(240, 150, 60, 255);
                    box(x + 13, 221, 2, 12, stem); box(x + 9, 224, 4, 3, stem); box(x + 15, 227, 4, 3, stem);
                    box(x + 10, 215, 8, 6, bud); box(x + 10, 213, 2, 2, bud); box(x + 16, 213, 2, 2, bud);
                }
            }
            for (int k = 0; cocoOn() && k < 9; k++) // the flower ring goes on top
                if (hand < 0 && barStart + k < (creative ? 9999 : barN) && (creative ? GRASS + barStart + k : bar[barStart + k]) == pick)
                    cocoDraw(coRing, 24, 73 + k * 28, 208, 1.2f);
            for (auto &v : ivy) box(v[0], v[1], v[2], v[3], C2D_Color32(v[4], v[5], v[6], 255));
            for (int i = 0; i < 3; i++) box(264, 80 + i * 4, 22, 4, C2D_Color32(i == 1 ? 255 : 196, i == 1 ? 244 : 140, i == 1 ? 230 : 180, 255)); // a little book
        }

        C2D_TargetClear(bottom, C2D_Color32(50, 50, 55, 255));
        C2D_SceneBegin(bottom);
        // cherry blossom theme: soft pink sky, a branch and drifting petals
        const u32 plum = C2D_Color32(110, 52, 72, 255), cream = C2D_Color32(255, 244, 222, 255),
                  wood = C2D_Color32(122, 74, 48, 255), gold = C2D_Color32(240, 175, 40, 255);
        auto flower = [](float x, float y) {
            const u32 petal = C2D_Color32(255, 140, 185, 255);
            C2D_DrawRectSolid(x + 3, y, 0, 4, 4, petal);
            C2D_DrawRectSolid(x, y + 3, 0, 4, 4, petal);
            C2D_DrawRectSolid(x + 6, y + 3, 0, 4, 4, petal);
            C2D_DrawRectSolid(x + 3, y + 6, 0, 4, 4, petal);
            C2D_DrawRectSolid(x + 3, y + 3, 0, 4, 4, C2D_Color32(255, 220, 90, 255));
        };
        scene((int)((osGetTime() / 16) % 1000000), 40, false); // same panorama as the main menu, no falling petals
        char s[256];
        C2D_Text t;
        const u32 white = C2D_Color32(255, 255, 255, 255);
        auto write = [&](const char *str, float x, float y, float size, u32 color) {
            C2D_TextBufClear(tb);
            C2D_TextParse(&t, tb, str);
            C2D_DrawText(&t, C2D_WithColor, x, y, 0, size, size, color);
        };
        // icon buttons: under the hotbar, or in their old corner while the inventory covers the screen
        {
            float ix = invOpen ? 196 : 112, iy = invOpen ? 6 : 76, cx = invOpen ? 266 : 176;
            auto box = [](float x, float y, float w, float h, u32 color) { C2D_DrawRectSolid(x, y, 0, w, h, color); };
            if (invOpen) { // back: an arrow
                C2D_DrawTriangle(ix + 2, iy + 14, plum, ix + 16, iy + 3, plum, ix + 16, iy + 25, plum, 0);
                box(ix + 16, iy + 10, 14, 8, plum);
            } else { // inventory: a little chest
                box(ix, iy + 2, 32, 26, plum);
                box(ix + 2, iy + 4, 28, 8, C2D_Color32(208, 146, 90, 255));
                box(ix + 2, iy + 14, 28, 12, C2D_Color32(176, 114, 68, 255));
                box(ix + 13, iy + 10, 6, 8, gold);
            }
            // chat: a speech bubble with three dots
            box(cx + 2, iy + 2, 30, 20, plum);
            box(cx, iy + 4, 34, 16, plum);
            box(cx + 3, iy + 4, 28, 16, white);
            C2D_DrawTriangle(cx + 6, iy + 21, plum, cx + 16, iy + 21, plum, cx + 6, iy + 29, plum, 0);
            for (int i = 0; i < 3; i++) box(cx + 8 + i * 7, iy + 10, 4, 4, C2D_Color32(224, 130, 155, 255));
        }
        if (!invOpen) {
            const int by = 76; // level with the chest and chat icons
            C2D_DrawRectSolid(216, by, 0, 100, 26, C2D_Color32(150, 90, 100, 255)); // HOME button
            write(menuPage(pick) == 0 ? "HOME" : menuPage(pick) == 1 ? "MORE" : menuPage(pick) == 2 ? "WOODS" : menuPage(pick) == 3 ? "PINK" : menuPage(pick) == 4 ? "BLOCKS" : "BUILD", 244, by + 5, 0.5f, white);
            if (!creative) {
                const u32 pinkFull = C2D_Color32(255, 110, 145, 255), pinkHalf = C2D_Color32(190, 100, 125, 255),
                          gone = C2D_Color32(80, 50, 55, 255), leaf = C2D_Color32(90, 165, 70, 255);
                float hy = !creative || pick < BED ? 6 : 126; // furniture rows take the top
                for (int i = 0; i < 10; i++) {
                    float x = 7 + i * 13, fx = 302 - i * 13;
                    if (cocoOn()) {
                        cocoDraw(health > i * 2 + 1 ? coHeart : coGone, 9, x, hy, 1.34f);
                        if (health == i * 2 + 1) cocoDraw(coHalf, 9, x, hy, 1.34f);
                        cocoDraw(hunger > i * 2 + 1 ? coFood : hunger > i * 2 ? coFoodHalf : coFoodGone, 9, fx, hy, 1.34f);
                        continue;
                    }
                    u32 heart = health > i * 2 + 1 ? pinkFull : health > i * 2 ? pinkHalf : gone;
                    C2D_DrawRectSolid(x + 1, hy, 0, 4, 2, heart);
                    C2D_DrawRectSolid(x + 7, hy, 0, 4, 2, heart);
                    C2D_DrawRectSolid(x, hy + 2, 0, 12, 4, heart);
                    C2D_DrawTriangle(x, hy + 6, heart, x + 12, hy + 6, heart, x + 6, hy + 12, heart, 0);
                    C2D_DrawRectSolid(x + 2, hy + 2, 0, 2, 2, C2D_Color32(255, 215, 225, 255));
                    u32 berry = hunger > i * 2 + 1 ? pinkFull : hunger > i * 2 ? pinkHalf : gone; // strawberries
                    C2D_DrawRectSolid(fx + 1, hy + 2, 0, 10, 5, berry);
                    C2D_DrawTriangle(fx + 1, hy + 7, berry, fx + 11, hy + 7, berry, fx + 6, hy + 12, berry, 0);
                    C2D_DrawRectSolid(fx + 2, hy, 0, 8, 2, leaf);
                    C2D_DrawRectSolid(fx + 3, hy + 4, 0, 1, 1, white);
                    C2D_DrawRectSolid(fx + 8, hy + 5, 0, 1, 1, white);
                    C2D_DrawRectSolid(fx + 5, hy + 7, 0, 1, 1, white);
                }
                if (air < AIR_MAX) // bubbles under your hearts
                    for (int i = 0; i < 10; i++)
                        if (air > i * AIR_MAX / 10) {
                            float x = 13 + i * 13;
                            C2D_DrawCircleSolid(x, hy + 20, 0, 5, C2D_Color32(70, 150, 230, 255));
                            C2D_DrawCircleSolid(x, hy + 20, 0, 3.5f, C2D_Color32(190, 230, 255, 255));
                            C2D_DrawCircleSolid(x - 1.5f, hy + 18.5f, 0, 1.2f, white);
                        }
                C2D_DrawRectSolid(70, 110, 0, 180, 15, C2D_Color32(255, 244, 222, 220));
                snprintf(s, sizeof(s), "Apples %d  Baked %d  Bread %d", apples, baked, bread);
                write(s, 76, 111, 0.4f, plum);
            }
            // bottom left: your skin
            drawMySkin(52, 144, 1.0f);
            // bottom right: mini map, 30 x 30 blocks around you, seen from above
            C2D_DrawRectSolid(220, 140, 0, 96, 96, wood);
            C2D_DrawRectSolid(223, 143, 0, 90, 90, C2D_Color32(60, 50, 60, 255));
            for (int i = 0; i < 30; i++)
                for (int k = 0; k < 30; k++) {
                    int mx = (int)p[0] - 15 + i, mz = (int)p[2] + 14 - k;
                    if (mx < 0 || mz < 0 || mx >= W || mz >= D) continue;
                    int y = H - 1;
                    while (y > 0 && !get(mx, y, mz)) y--;
                    int block = get(mx, y, mz), light = 70 + y * 30 / H; // higher is brighter
                    if (block)
                        C2D_DrawRectSolid(223 + i * 3, 143 + k * 3, 0, 3, 3,
                                          C2D_Color32(rgb[block][0] * light / 100, rgb[block][1] * light / 100, rgb[block][2] * light / 100, 255));
                }
            // you, with a dot showing where you look
            C2D_DrawRectSolid(266, 186, 0, 5, 5, C2D_Color32(220, 30, 50, 255));
            C2D_DrawRectSolid(267 + sinf(yaw) * 6, 187 - cosf(yaw) * 6, 0, 3, 3, white);
        }
        for (int i = 0; (creative && menuPage(pick) == 1 && i < BIRCH - BED) || (creative && menuPage(pick) == 2 && i <= MICROWAVE - SOFA); i++) { // furniture, two rows of six
            int type = (menuPage(pick) == 1 ? BED : SOFA) + i, x = 4 + (i % 6) * 52, y = 4 + (i / 6) * 29;
            C2D_DrawRectSolid(x, y, 0, 50, 27, type == pick ? gold : wood);
            C2D_DrawRectSolid(x + 2, y + 2, 0, 46, 23, C2D_Color32(150, 90, 100, 255));
            if (creative) snprintf(s, sizeof(s), "%s", names[type]);
            else snprintf(s, sizeof(s), "%s\n%d", names[type], have[type]);
            C2D_TextBufClear(tb);
            C2D_TextParse(&t, tb, s);
            C2D_DrawText(&t, C2D_WithColor, x + 4, y + (creative ? 8 : 3), 0, 0.36f, 0.36f, C2D_Color32(255, 255, 255, 255));
        }
        for (int i = 0; creative && menuPage(pick) == 3 && i < 5; i++) { // woods, door, chest
            const int five[5] = {BIRCH, OAK, REDWOOD, DOOR, CHEST};
            int type = five[i], x = 4 + i * 63;
            C2D_DrawRectSolid(x, 4, 0, 60, 38, type == pick ? gold : wood);
            C2D_DrawRectSolid(x + 3, 7, 0, 54, 32, C2D_Color32(rgb[type][0] * 3 / 5, rgb[type][1] * 3 / 5, rgb[type][2] * 3 / 5, 255));
            if (creative) snprintf(s, sizeof(s), "%s", names[type]);
            else snprintf(s, sizeof(s), "%s\n%d", names[type], have[type]);
            C2D_TextBufClear(tb);
            C2D_TextParse(&t, tb, s);
            C2D_DrawText(&t, C2D_WithColor, x + 6, 10, 0, 0.42f, 0.42f, C2D_Color32(255, 255, 255, 255));
        }
        for (int i = 0; creative && menuPage(pick) == 5 && i < 6; i++) { // building blocks, six at a time
            int type = NEWBLOCK + (pick - NEWBLOCK) / 6 * 6 + i, x = 4 + i * 52;
            if (type >= TYPES) break;
            if (type == GAP || type == PORTALID) continue;
            C2D_DrawRectSolid(x, 4, 0, 50, 38, type == pick ? gold : wood);
            C2D_DrawRectSolid(x + 2, 6, 0, 46, 34, C2D_Color32(70, 62, 58, 255));
            drawIcon(type, x + 13, 6);
            if (creative) snprintf(s, sizeof(s), "%s", names[type]);
            else snprintf(s, sizeof(s), "%s %d", names[type], have[type]);
            C2D_TextBufClear(tb);
            C2D_TextParse(&t, tb, s);
            C2D_DrawText(&t, C2D_WithColor, x + 3, 29, 0, 0.3f, 0.3f, C2D_Color32(255, 255, 255, 255));
        }
        for (int i = 0; creative && menuPage(pick) == 4 && i < 6; i++) { // the pink set
            int type = PLANKP + i, x = 4 + i * 52;
            C2D_DrawRectSolid(x, 4, 0, 50, 38, type == pick ? gold : wood);
            C2D_DrawRectSolid(x + 2, 6, 0, 46, 34, C2D_Color32(176, 96, 126, 255));
            if (creative) snprintf(s, sizeof(s), "%s", names[type]);
            else snprintf(s, sizeof(s), "%s\n%d", names[type], have[type]);
            C2D_TextBufClear(tb);
            C2D_TextParse(&t, tb, s);
            C2D_DrawText(&t, C2D_WithColor, x + 4, 10, 0, 0.33f, 0.33f, C2D_Color32(255, 255, 255, 255));
        }
        syncBar();
        if (!invOpen && (!creative || pick < BED)) { // 9 slot hotbar, it slides when you hold a block past the end
            int at = pick - GRASS;
            if (!creative) {
                at = -1;
                for (int i = 0; i < barN; i++)
                    if (bar[i] == pick) at = i;
                if (barStart > (barN > 9 ? barN - 9 : 0)) barStart = barN > 9 ? barN - 9 : 0;
            }
            if (at >= 0 && (!creative || at < 12)) {
                if (at < barStart) barStart = at;
                if (at > barStart + 8) barStart = at - 8;
            }
            for (int i = 0; i < 6; i++) { // pastel bar above it
                const u8 pastel[6][3] = {{255,236,214}, {255,214,224}, {236,208,240}, {208,220,248}, {204,240,232}, {226,244,206}};
                C2D_DrawRectSolid(7 + i * 51, 22, 0, 51, 5, C2D_Color32(pastel[i][0], pastel[i][1], pastel[i][2], 255));
            }
            C2D_DrawRectSolid(3, 28, 0, 314, 40, C2D_Color32(58, 34, 24, 255));
            C2D_DrawRectSolid(5, 30, 0, 310, 36, C2D_Color32(122, 80, 50, 255));
            for (int k = 0; k < 9; k++) {
                const bool empty = !creative && barStart + k >= barN;
                int type = creative ? GRASS + barStart + k : empty ? GRASS : bar[barStart + k], x = 7 + k * 34, tile = type == GRASS ? 1 : type == PLANK ? 7 : type == SAND ? 8 : type == GLASS ? 9 : type >= ROSE ? type + 1 : type;
                C2D_DrawRectSolid(x + 1, 32, 0, 32, 32, C2D_Color32(168, 124, 80, 255));
                C2D_DrawRectSolid(x + 3, 34, 0, 28, 28, C2D_Color32(74, 96, 54, 255));
                if (empty) continue;
                if (!creative && type >= BED && !isCute(type) && type != TNT) C2D_DrawRectSolid(x + 7, 38, 0, 20, 20, C2D_Color32(rgb[type][0], rgb[type][1], rgb[type][2], 255));
                else {
                if (isCute(type)) tile = CUTE_TILE + type - NEWBLOCK - 16;
                if (type == TNT) tile = 80;
                float left = (tile % 4) * 0.25f, up = 1 - (tile / 4) * 0.03125f;
                Tex3DS_SubTexture sub = {16, 16, left, up, left + 0.25f, up - 0.03125f};
                C2D_Image img = {&tex, &sub};
                C2D_DrawImageAt(img, x + 5, 36, 0, nullptr, 1.5f, 1.5f);
                }
                if (!creative) {
                    snprintf(s, sizeof(s), "%d", have[type]);
                    write(s, x + 19, 50, 0.45f, C2D_Color32(30, 25, 30, 255));
                    write(s, x + 18, 49, 0.45f, C2D_Color32(255, 255, 255, 255));
                }
            }
            if (at >= barStart && at < barStart + 9) { // pink frame on the chosen slot
                float x = 7 + (at - barStart) * 34;
                const u32 rim = C2D_Color32(255, 170, 200, 255), shine = C2D_Color32(255, 236, 242, 255);
                for (int k = 0; k < 2; k++) {
                    float o = k ? 0 : 2, w = 34 + 2 * o;
                    u32 col = k ? shine : rim;
                    C2D_DrawRectSolid(x - o, 31 - o, 0, w, 2, col);
                    C2D_DrawRectSolid(x - o, 63 + o, 0, w, 2, col);
                    C2D_DrawRectSolid(x - o, 31 - o, 0, 2, w, col);
                    C2D_DrawRectSolid(x + 32 + o, 31 - o, 0, 2, w, col);
                }
            }
            const int vine[6][2] = {{-2,25}, {312,25}, {-2,61}, {312,61}, {105,63}, {207,63}}; // blossoms on the hotbar
            for (auto &q : vine) flower(q[0], q[1]);
        }
        if (!invOpen) { // cherry blossoms and petals around the edges
            const int edge[14][2] = {{-3,76}, {7,86}, {-2,98}, {1,112}, {-4,124}, {313,76}, {303,86}, {312,98}, {309,112}, {314,124},
                                     {-2,230}, {9,233}, {104,231}, {207,231}};
            for (auto &q : edge) flower(q[0], q[1]);
            const int petals[12][2] = {{13,42}, {5,74}, {12,100}, {3,134}, {303,42}, {311,76}, {300,100}, {314,132},
                                       {24,234}, {118,226}, {196,228}, {160,233}};
            for (auto &q : petals) C2D_DrawRectSolid(q[0], q[1], 0, 4, 3, C2D_Color32(255, 165, 200, 255));
        }
        if (invOpen) {
            Inv inv = {have, &pick, &hunger, &sticks, &pickaxe, &hoe, &wheat, &bread,
                       {&cookedFish, &bread, &bakedPotato, &baked, &apples, &veg[3], &veg[2], &veg[0], &veg[1], &fish},
                       creative, names, rgb, p, yaw, msg, &invOpen, &hand, &handPick, gear};
            const int wasMode = railMode, wasDeco = decoMode;
            invMenu(inv, tb, invTap, tapX, tapY);
            if (railMode != wasMode || decoMode != wasDeco) railPick = pick, railHand = hand;
            if (!invOpen) saveRails(seed), saveDeco(seed), saveOres(), mcFoodFile(seed, true);
        }
        if ((railMode || decoMode) && (pick != railPick || hand != railHand)) railMode = decoMode = 0; // you picked something else
        invTap = false;
        C3D_FrameEnd(0);
        if (invKeyboard()) last = osGetTime();
    }
    setRain(0);
    if (inEnd) { leaveEnd(p); yaw = endYaw; } // quitting in The End puts your world back first
    if (inNether) { // quitting in the Nether: you wake up at your portal
        swapDimension();
        memcpy(p, portalHome, sizeof(portalHome));
    }
    saveRails(seed);
    saveDeco(seed);
    saveNether(seed);
    collectDrops(); // anything still on the ground goes in your inventory before saving
    saveXp(seed);
    saveSweet(seed);
    if (FILE *f = lanRole ? nullptr : fopen(path, "wb")) { // shared worlds are not saved
        Save sv = {MAGIC, p[0], p[1], p[2], yaw, pitch, dayTime, health, hunger, apples, creative, sticks, pickaxe, {0}};
        for (int i = 0; i < 32; i++) sv.have[i] = have[i];
        fwrite(&sv, sizeof(sv), 1, f);
        writeBytes(f, map, 0);
        int more[32] = {0};
        for (int i = 32; i < TYPES && i < 64; i++) more[i - 32] = have[i];
        fwrite(more, sizeof(more), 1, f);
        fwrite(off, sizeof(off), 1, f);
        fwrite(&baked, sizeof(baked), 1, f);
        int farm[4] = {hoe, seeds, wheat, bread};
        fwrite(farm, sizeof(farm), 1, f);
        int extra[5] = {veg[0], veg[1], veg[2], veg[3], bakedPotato};
        fwrite(extra, sizeof(extra), 1, f);
        int sea[2] = {fish, cookedFish};
        fwrite(sea, sizeof(sea), 1, f);
        int late[64] = {0};
        for (int i = 64; i < TYPES && i < 128; i++) late[i - 64] = have[i];
        fwrite(late, sizeof(late), 1, f);
        int newest[128] = {0};
        for (int i = 128; i < TYPES && i < 256; i++) newest[i - 128] = have[i];
        fwrite(newest, sizeof(newest), 1, f);
        fwrite(&HIGHMAGIC, sizeof(HIGHMAGIC), 1, f);
        writeBytes(f, map, 8);
        const int count = TYPES > 256 ? TYPES - 256 : 0;
        fwrite(&count, sizeof(count), 1, f);
        for (int i = 256; i < TYPES; i++) fwrite(&have[i], sizeof(int), 1, f);
        fclose(f);
    }
    saveChests(chestPath);
    if (FILE *f = fopen(gearPath, "wb")) {
        fwrite(gear, sizeof(gear), 1, f);
        fclose(f);
    }
    saveOres();
    mcFoodFile(seed, true);
    saveShop();
    C3D_FrameBegin(C3D_FRAME_SYNCDRAW); // wait for the GPU before freeing
    if (playerVbo) linearFree(playerVbo);
    if (lanVbo) linearFree(lanVbo);
    C3D_FrameEnd(0);
    C2D_Prepare();
    shaderProgramFree(&program);
    DVLB_Free(dvlb);
    linearFree(vbo);
    if (heldVbo) linearFree(heldVbo);
    linearFree(mobVbo);
    C3D_TexDelete(&tex);
    freePets();
    C2D_TextBufDelete(tb);
    HIDUSER_DisableGyroscope();
    irrstExit();
    osSetSpeedupEnable(false);
}
