#pragma once
// Raw iron, raw gold, ingots and emeralds, with their pictures. Diamonds stay in gems.diamonds.
// Include after items.h. Saved per world in w<seed>.ores, so old saves are left as they are.
namespace bw {

enum { RAWIRON, RAWGOLD, IRONINGOT, GOLDINGOT, EMERALD, MINERALS, DIAMONDGEM = MINERALS }; // DIAMONDGEM is only a picture
static int mineral[MINERALS];
static unsigned mineralSeed = 0;
static const char *mineralNames[MINERALS + 1] = {"Raw iron", "Raw gold", "Iron ingot", "Gold ingot", "Emerald", "Diamond"};

static void loadOres(unsigned seed) {
    mineralSeed = seed;
    memset(mineral, 0, sizeof(mineral));
    char path[64];
    snprintf(path, sizeof(path), "sdmc:/3ds/BlockWorld3D/w%u.ores", seed);
    if (FILE *f = fopen(path, "r")) {
        for (int &m : mineral)
            if (fscanf(f, "%d", &m) != 1 || m < 0) m = 0;
        fclose(f);
    }
}
static void saveOres() {
    char path[64];
    snprintf(path, sizeof(path), "sdmc:/3ds/BlockWorld3D/w%u.ores", mineralSeed);
    if (FILE *f = fopen(path, "w")) {
        for (int m : mineral) fprintf(f, "%d ", m);
        fclose(f);
    }
}
// the pickaxe tier each ore needs, like Minecraft: 0 wood, 1 stone, 2 iron
static int oreTier(int ore) {
    return ore == IRON_ORE || ore == LAPIS_ORE ? 1 : ore == GOLD_ORE || ore == REDSTONE_ORE || ore == EMERALD_ORE || ore == DIAMOND_ORE ? 2 : 0;
}
// 16 x 16 pixel pictures. K edge, d dark, m middle, l light, w shine
static void drawMineral(int id, float x, float y, float px = 1.5f) {
    static const char *ingot[16] = {
        "................", "................", "................", "................",
        "......KKKKKKK...", ".....KwwllllmK..", "....KwllllllmK..", "...KllllllllmdK.",
        "..KllllllllmddK.", ".KmmmmmmmmmdddK.", ".KmmmmmmmmmddK..", ".KddddddddddK...",
        "..KKKKKKKKKK....", "................", "................", "................"};
    static const char *raw[16] = {
        "................", "................", "......KKK.......", "....KKwlmKK.....",
        "...KwllmmmmKK...", "...KllmmdmlmmK..", "..KlmmmmmmwlmdK.", "..KmmdmmmmllmdK.",
        "..KmlwmmmmmmddK.", "...KllmmdmmdddK.", "...KmmmmmmmddK..", "....KdmmddddK...",
        ".....KKdddKK....", ".......KKK......", "................", "................"};
    static const char *diamond[16] = {
        "................", "................", "....KKKKKKKK....", "...KwwlllllmK...",
        "..KwllllllmmmK..", ".KllllllllmmmmK.", ".KmmmmmmmmmmmdK.", "..KmllmmmmmmdK..",
        "...KmllmmmmdK...", "....KmlmmmdK....", ".....KmmmdK.....", "......KmdK......",
        ".......KK.......", "................", "................", "................"};
    static const char *emerald[16] = {
        "................", "......KKKK......", ".....KwllmK.....", "....KwllmmmK....",
        "...KwllmmmmmK...", "...KllmwllmdK...", "...KllmllmmdK...", "...KllmllmmdK...",
        "...KllmllmmdK...", "...KllmmmmmdK...", "...KmmmmmmddK...", "....KmmmmddK....",
        ".....KmdddK.....", "......KKKK......", "................", "................"};
    // dark, middle, light for each one
    static const u8 tone[MINERALS + 1][3][3] = {
        {{160,124,104}, {204,168,142}, {234,206,186}}, {{190,126,30}, {240,180,50}, {255,222,110}},
        {{140,142,152}, {200,202,208}, {240,240,244}}, {{196,140,20}, {250,196,48}, {255,232,120}},
        {{10,124,62}, {26,190,96}, {110,236,160}},     {{34,150,160}, {80,214,214}, {170,244,240}}};
    const char *const *art = id == IRONINGOT || id == GOLDINGOT ? ingot : id == EMERALD ? emerald : id == DIAMONDGEM ? diamond : raw;
    for (int r = 0; r < 16; r++)
        for (int c = 0; c < 16; c++) {
            const char p = art[r][c];
            if (p == '.') continue;
            const u8 *v = tone[id][p == 'l' ? 2 : p == 'm' ? 1 : 0];
            const u32 color = p == 'w' ? C2D_Color32(255, 255, 255, 255)
                            : p == 'K' ? C2D_Color32(tone[id][0][0] / 2, tone[id][0][1] / 2, tone[id][0][2] / 2, 255)
                                       : C2D_Color32(v[0], v[1], v[2], 255);
            C2D_DrawRectSolid(x + c * px, y + r * px, 0, px, px, color);
        }
}
}
