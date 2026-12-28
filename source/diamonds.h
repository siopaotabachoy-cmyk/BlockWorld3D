#pragma once
// Diamonds (mined in Survival) and the skins bought with them, shared by all worlds
#include <3ds.h>
#include <cstdio>
#include <cstring>

#define DIAMOND_FILE "sdmc:/3ds/BlockWorld3D/diamonds.bin"
const int SHOP_SKINS = 140; // 4 outfits + 80 ice + 56 myths
const int SKIN_WAS = 43, SKIN_PRICE = 30; // "30% off"
static struct { int diamonds; u8 owned[SHOP_SKINS]; } gems;

static void loadGems() {
    if (FILE *f = fopen(DIAMOND_FILE, "rb")) {
        if (fread(&gems, sizeof(gems), 1, f) != 1 || gems.diamonds < 0) memset(&gems, 0, sizeof(gems));
        fclose(f);
    }
}
static bool saveGems() {
    FILE *f = fopen(DIAMOND_FILE, "wb");
    if (!f) return false;
    bool ok = fwrite(&gems, sizeof(gems), 1, f) == 1;
    return !fclose(f) && ok;
}
