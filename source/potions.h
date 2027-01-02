#pragma once
// Potions. Saved per world in w<seed>.potions, so old saves are left as they are.
// Include after stations.h
namespace bw {

enum { HEAL_POTION, SPEED_POTION, BREATH_POTION, POTIONS };
static int potion[POTIONS];                 // how many you carry
static int potionAsk = -1;                  // the one you tapped to drink
static float speedTime = 0, breathTime = 0; // seconds left of each effect
static unsigned potionSeed = 0;

static void loadPotions(unsigned seed) {
    potionSeed = seed;
    potionAsk = -1;
    speedTime = breathTime = 0;
    memset(potion, 0, sizeof(potion));
    char path[64];
    snprintf(path, sizeof(path), "sdmc:/3ds/BlockWorld3D/w%u.potions", seed);
    if (FILE *f = fopen(path, "r")) {
        for (int &n : potion)
            if (fscanf(f, "%d", &n) != 1 || n < 0) n = 0;
        fclose(f);
    }
}
static void savePotions() {
    char path[64];
    snprintf(path, sizeof(path), "sdmc:/3ds/BlockWorld3D/w%u.potions", potionSeed);
    if (FILE *f = fopen(path, "w")) {
        for (int n : potion) fprintf(f, "%d ", n);
        fclose(f);
    }
}
}
