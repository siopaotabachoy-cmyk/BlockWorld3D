// 4 more foods. Include from world.h after items.h and ores.h. Saved per world in w<seed>.mcf
namespace bw {
const int MCFOOD_HAND = 27, MCFOODS = 4; // held item numbers 27..30
static int mcFood[MCFOODS];
static const int mcFoodValue[MCFOODS] = {10, 8, 8, 7};
static const char *mcFoodCost[MCFOODS] = {"Needs 4 gold ingots, 1 apple", "Needs 4 gold ingots, 1 carrot",
                                          "Needs 2 wheat, 1 apple", "Needs 1 carrot, 1 potato"};
static void mcFoodFile(unsigned seed, bool save) {
    char path[64];
    snprintf(path, sizeof(path), "sdmc:/3ds/BlockWorld3D/w%u.mcf", seed);
    if (!save) memset(mcFood, 0, sizeof(mcFood));
    if (FILE *f = fopen(path, save ? "w" : "r")) {
        for (int &m : mcFood)
            if (save) fprintf(f, "%d ", m);
            else if (fscanf(f, "%d", &m) != 1 || m < 0) m = 0;
        fclose(f);
    }
}
// makes one if you have what it needs
static bool mcFoodMake(int i, int *apple, int *carrot, int *potato, int *wheat) {
    int *gold = &mineral[GOLDINGOT];
    if (i == 0 && *gold >= 4 && *apple >= 1) *gold -= 4, --*apple;
    else if (i == 1 && *gold >= 4 && *carrot >= 1) *gold -= 4, --*carrot;
    else if (i == 2 && *wheat >= 2 && *apple >= 1) *wheat -= 2, --*apple;
    else if (i == 3 && *carrot >= 1 && *potato >= 1) --*carrot, --*potato;
    else return false;
    mcFood[i]++;
    return true;
}
}
