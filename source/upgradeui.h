#pragma once
// The pictures for the upgrade screen (invTab 10) and the enchanting screen (invTab 9).
// Same wood buttons and pixel letters as the game's other menus.
// pause.h keeps ui.h inside pm (main.cpp has its own copies of these names), so we do too
namespace pm {
#include "ui.h"
}
namespace bw {
using pm::pill;
using pm::pixelText;
using pm::uiRect;
using pm::woodButton;

static void upCard(float x, float y, float w, float h, u32 face) { // cream card with a brown rim
    pill(x + 2, y + 3, w, h, C2D_Color32(30, 15, 25, 60));
    pill(x, y, w, h, UI_RGB(150, 100, 92));
    pill(x + 2, y + 2, w - 4, h - 4, face);
}
static void upItem(int item, float x, float y, float px) { // the same pixel art as in your hand
    for (int i = 0; i < 256; i++) {
        char c = itemArt[item][i / 16][i % 16];
        if (c == '.') continue;
        const bool dk = c >= 'A' && c <= 'Z';
        const u8 *col = itemColor(item, c - (dk ? 'A' : 'a'));
        const int d = dk ? 42 : 100;
        uiRect(x + i % 16 * px, y + i / 16 * px, px, px, C2D_Color32(col[0] * d / 100, col[1] * d / 100, col[2] * d / 100, 255));
    }
}
static void upGem(float x, float y, bool full) { // one little diamond-shaped pip
    const u32 rim = UI_RGB(96, 66, 62), in = full ? UI_RGB(255, 140, 190) : UI_RGB(214, 196, 188);
    const int half[9] = {0, 1, 2, 3, 4, 3, 2, 1, 0};
    for (int r = 0; r < 9; r++) uiRect(x + 4 - half[r], y + r, half[r] * 2 + 1, 1, rim);
    for (int r = 2; r < 7; r++) uiRect(x + 5 - half[r], y + r, half[r] * 2 - 1, 1, in);
}
// one tool on the upgrade screen. item 0 = pickaxe, 13 = sword. tier is what you have now
static void upToolCard(float x, int item, int tier, bool can, const char *cost, const char *sticks) {
    const u32 ink = UI_RGB(96, 66, 62);
    upCard(x, 66, 128, 122, UI_RGB(255, 248, 238));
    pixelText(item ? "Sword" : "Pickaxe", x + 64, 73, 1, ink);
    pill(x + 40, 85, 48, 48, UI_RGB(228, 208, 198));
    upItem(item, x + 40, 85, 3);
    pixelText(tierNames[tier], x + 64, 138, 1, ink);
    for (int i = 0; i < 4; i++) upGem(x + 38 + i * 14, 148, i <= tier);
    if (tier == 3) { pixelText("Best!", x + 64, 170, 1, ink); return; }
    pixelText(cost, x + 64, 163, 1, can ? UI_RGB(70, 120, 50) : UI_RGB(190, 70, 90));
    pixelText(sticks, x + 64, 175, 1, ink);
}
// one row on the Build screen. which: 0 sapling, 1 ladder, 2 wood stairs, 3 stone stairs
static void upBuildRow(int which, int count, bool can) {
    const u32 ink = UI_RGB(96, 66, 62), wood = UI_RGB(170, 132, 80), dark = UI_RGB(120, 86, 48);
    const float y = 64 + which * 40;
    const char *name[4] = {"Sapling", "Ladder", "Wood stairs", "Stone stairs"};
    const char *cost[4] = {"From leaves", "7 Sticks > 3", "6 Planks > 4", "6 Stone > 4"};
    upCard(43, y, 208, 36, can ? UI_RGB(255, 236, 170) : UI_RGB(255, 248, 238));
    pill(48, y + 3, 30, 30, UI_RGB(228, 208, 198));
    if (which == 0) {
        uiRect(61, y + 20, 4, 10, dark);
        uiRect(53, y + 11, 20, 10, UI_RGB(240, 155, 190));
        uiRect(57, y + 6, 12, 6, UI_RGB(250, 178, 208));
    } else if (which == 1) {
        uiRect(53, y + 6, 3, 24, dark);
        uiRect(70, y + 6, 3, 24, dark);
        for (int i = 0; i < 4; i++) uiRect(56, y + 9 + i * 6, 14, 2, wood);
    } else {
        const u32 c = which == 2 ? wood : UI_RGB(140, 140, 148), top = which == 2 ? UI_RGB(198, 160, 104) : UI_RGB(172, 172, 180);
        uiRect(52, y + 19, 22, 11, c);
        uiRect(63, y + 8, 11, 11, c);
        uiRect(52, y + 19, 11, 2, top);
        uiRect(63, y + 8, 11, 2, top);
    }
    pixelText(name[which], 86 + (strlen(name[which]) * 7 - 2) / 2.0f, y + 8, 1, ink);
    pixelText(cost[which], 86 + (strlen(cost[which]) * 7 - 2) / 2.0f, y + 22, 1, ink);
    char n[12];
    snprintf(n, sizeof(n), "%d", count > 99 ? 99 : count);
    pixelText(n, 232, y + 15, 1, ink);
    woodButton(254, y + 5, 54, 24, count > 0, "Use");
}
// one row on the enchanting screen. which: 0 sharpness, 1 efficiency, 2 protection
static void upEnchantRow(int which, int level, bool can, const char *cost) {
    const u32 ink = UI_RGB(96, 66, 62);
    const float y = 68 + which * 50;
    const char *name[3] = {"Sharpness", "Efficiency", "Protection"};
    upCard(43, y, 267, 44, can ? UI_RGB(255, 236, 170) : UI_RGB(255, 248, 238)); // gold when you can pay
    pill(49, y + 6, 32, 32, UI_RGB(228, 208, 198));
    if (which == 2) drawArmor(1, 3, 53, y + 10, 3);
    else upItem(which == 0 ? 13 : 0, 49, y + 6, 2);
    pixelText(name[which], 88 + (strlen(name[which]) * 7 - 2) / 2.0f, y + 10, 1, ink);
    for (int i = 0; i < 3; i++) upGem(88 + i * 14, y + 25, i < level);
    if (level == 3) { pixelText("Max!", 265, y + 19, 1, ink); return; }
    char levels[16], lapis[16];
    snprintf(levels, sizeof(levels), "%d levels", enchantLevels(level + 1));
    snprintf(lapis, sizeof(lapis), "%d lapis", enchantLapis(level + 1));
    const u32 price = can ? UI_RGB(70, 120, 50) : UI_RGB(190, 70, 90);
    pixelText(levels, 265, y + 12, 1, price);
    pixelText(lapis, 265, y + 26, 1, price);
}
}
