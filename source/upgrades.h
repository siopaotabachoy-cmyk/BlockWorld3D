#pragma once
// Tool tiers, enchantments and your XP levels. Plain C++ with no 3DS calls.
// Everything is kept in spare bits of gear[1] (bits 0..7 are the armor), so old saves still load.
namespace bw {

static int xpLevel = 0, xpPoints = 0; // points toward the next level
// the same level costs as Minecraft
static int xpNeed(int level) { return level < 16 ? 2 * level + 7 : level < 31 ? 5 * level - 38 : 9 * level - 158; }

// where each value starts in gear[1], two bits each (0..3)
enum { PICK_TIER = 8, SWORD_TIER = 10, SHARPNESS = 12, EFFICIENCY = 14, PROTECTION = 16 };
static int upGet(int gear, int at) { return (gear >> at) & 3; }
static void upSet(int &gear, int at, int value) { gear = (gear & ~(3 << at)) | (value << at); }

static const char *tierNames[4] = {"Wood", "Stone", "Iron", "Diamond"};
static int toolsShown = 0; // a copy of gear[1], so the tool pictures know their tier

// sword hits: wood 6, stone 7, iron 8, diamond 9, and 2 more for each Sharpness
static int swordDamage(int gear) { return 6 + upGet(gear, SWORD_TIER) + 2 * upGet(gear, SHARPNESS); }
// how many times faster your pickaxe digs stone
static float mineSpeed(int gear) {
    const float tier[4] = {1.0f, 1.5f, 2.0f, 2.7f};
    return tier[upGet(gear, PICK_TIER)] * (1 + 0.3f * upGet(gear, EFFICIENCY));
}
// the next enchantment level costs 3, 6, 9 levels and 1, 2, 3 lapis
static int enchantLevels(int next) { return 3 * next; }
static int enchantLapis(int next) { return next; }
static void gainXp(int points) { // for XP that doesn't come from an orb
    for (xpPoints += points; xpPoints >= xpNeed(xpLevel);) xpPoints -= xpNeed(xpLevel), xpLevel++;
}
// takes levels and keeps the bar below the next level, so you don't get a level straight back
static void spendLevels(int levels) {
    xpLevel -= levels;
    if (xpLevel < 0) xpLevel = 0;
    if (xpPoints >= xpNeed(xpLevel)) xpPoints = xpNeed(xpLevel) - 1;
}
}
