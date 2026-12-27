#pragma once
// Creative-style inventory with tabs. Include after pets.h
namespace bw {
struct Inv {
    int *have, *pick, *hunger, *sticks, *pickaxe, *hoe, *wheat, *bread;
    int *food[10]; bool creative; const char **names; const int (*rgb)[3];
    const float *pos; float yaw; char *msg; bool *open;
};
static int invTab = 0, invPage = 0;
static const char *invTabs[5] = {"Blocks", "Tools", "Food", "Mobs", "Craft"};
static const char *foodNames[10] = {"Cooked fish", "Bread", "Baked potato", "Baked apple", "Apple", "Cabbage", "Tomato", "Carrot", "Potato", "Raw fish"};
static const int foodValue[10] = {8, 8, 8, 8, 4, 4, 3, 3, 0, 0};

static bool placeable(int t) { return (t >= GRASS && t <= MICROWAVE && t != WATER) || t == DOOR || t == CHEST || t >= PLANKP; }
static void summon(int i, const float *pos, float yaw) {
    Pet &p = pets[i];
    if (!p.count && i >= PET_TYPES) loadCritterPet(p, i - PET_TYPES);
    if (!p.count) return;
    const float far[4] = {3, 2, 4, 1.5f};
    for (float d : far)
        for (int up = 0; up < 3; up++) {
            float x = pos[0] + sinf(yaw) * d, y = pos[1] + up, z = pos[2] + cosf(yaw) * d;
            if (!blocked(x, y, z)) { p.x = x; p.y = y; p.z = z; p.vy = 0; p.wait = 1; return; }
        }
    p.x = pos[0]; p.y = pos[1]; p.z = pos[2];
}
// down = tapped this frame at (tx, ty). draws too, so call it while drawing the bottom screen
static void invMenu(Inv &v, C2D_TextBuf tb, bool down, int tx, int ty) {
    const u32 panel = C2D_Color32(198, 198, 198, 255), slot = C2D_Color32(139, 139, 139, 255),
              dark = C2D_Color32(55, 55, 55, 255), white = C2D_Color32(255, 255, 255, 255),
              green = C2D_Color32(60, 140, 40, 255);
    auto text = [&](const char *s, float x, float y, float size, u32 c) {
        C2D_Text t;
        C2D_TextBufClear(tb);
        C2D_TextParse(&t, tb, s);
        C2D_DrawText(&t, C2D_WithColor, x, y, 0, size, size, c);
    };
    auto box = [&](int x, int y, int w, int h, u32 fill) { // beveled like Minecraft
        C2D_DrawRectSolid(x, y, 0, w, h, white);
        C2D_DrawRectSolid(x, y, 0, w - 2, h - 2, dark);
        C2D_DrawRectSolid(x + 2, y + 2, 0, w - 4, h - 4, fill);
    };
    auto hitBox = [&](int x, int y, int w, int h) { return down && tx >= x && tx < x + w && ty >= y && ty < y + h; };
    C2D_DrawRectSolid(0, 40, 0, 320, 200, panel);
    for (int i = 0; i < 5; i++) {
        if (hitBox(i * 64, 40, 64, 26)) {
            invPage = invTab == i ? invPage + 1 : 0; // tap a tab again for the next page
            invTab = i;
            down = false;
        }
        box(i * 64, 40, 64, 26, i == invTab ? panel : slot);
        text(invTabs[i], i * 64 + 9, 45, 0.45f, dark);
    }
    char s[48];
    // one cell of the 6 x 4 grid. returns true when tapped
    auto cell = [&](int k, const char *name, int count, u32 icon, bool selected) {
        int x = 4 + (k % 6) * 52, y = 68 + (k / 6) * 43;
        box(x, y, 51, 42, selected ? white : slot);
        C2D_DrawRectSolid(x + 17, y + 4, 0, 16, 16, icon);
        text(name, x + 3, y + 21, 0.3f, dark);
        if (count >= 0) { snprintf(s, sizeof(s), "%d", count); text(s, x + 3, y + 30, 0.35f, dark); }
        return hitBox(x, y, 51, 42);
    };
    if (invTab == 0) {
        int list[TYPES], n = 0;
        for (int t = GRASS; t < TYPES; t++)
            if (placeable(t)) list[n++] = t;
        if (invPage * 24 >= n) invPage = 0;
        for (int k = 0; k < 24 && invPage * 24 + k < n; k++) {
            int t = list[invPage * 24 + k];
            if (cell(k, v.names[t], v.creative ? -1 : v.have[t], C2D_Color32(v.rgb[t][0], v.rgb[t][1], v.rgb[t][2], 255), t == *v.pick)) {
                *v.pick = t;
                *v.open = false;
            }
        }
    } else if (invTab == 1) {
        int *own[2] = {v.pickaxe, v.hoe};
        const char *tool[2] = {"Pickaxe", "Hoe"};
        for (int i = 0; i < 2; i++)
            if (cell(i, tool[i], *own[i], i ? C2D_Color32(170, 132, 80, 255) : C2D_Color32(130, 130, 135, 255), false)) {
                if (v.creative) *own[i] = 1;
                else if (!*own[i]) strcpy(v.msg, "Make it in the Craft tab");
            }
        if (cell(2, "Sticks", *v.sticks, C2D_Color32(110, 80, 45, 255), false) && v.creative) *v.sticks += 8;
    } else if (invTab == 2) {
        const u32 col[10] = {0xFF3C78C8, 0xFF3296D2, 0xFF50AAD2, 0xFF2864BE, 0xFF2828D2, 0xFF5ABE82, 0xFF1E28D2, 0xFF1973E1, 0xFF5591B9, 0xFFC8A08C};
        for (int i = 0; i < 10; i++)
            if (cell(i, foodNames[i], *v.food[i], col[i], false)) {
                if (v.creative) (*v.food[i])++;
                else if (*v.food[i] > 0 && foodValue[i] && *v.hunger < 20) {
                    (*v.food[i])--;
                    *v.hunger = *v.hunger + foodValue[i] > 20 ? 20 : *v.hunger + foodValue[i];
                    playSfx(SFX_EAT);
                }
            }
    } else if (invTab == 3) {
        int k = 0;
        for (int i = 0; i < PET_TYPES + CRITTERS; i++) {
            if (i < PET_TYPES && !pets[i].count) continue;
            char name[16];
            if (i < PET_TYPES) snprintf(name, sizeof(name), "Addon %d", i + 1);
            else snprintf(name, sizeof(name), "%s", critterNames[i - PET_TYPES]);
            if (cell(k++, name, -1, green, false)) {
                summon(i, v.pos, v.yaw);
                *v.open = false;
                strcpy(v.msg, "Mob brought to you");
            }
        }
    } else {
        int *have = v.have, &sticks = *v.sticks, &wheat = *v.wheat;
        const char *recipes[12] = {"1 Wood > 4 Planks", "2 Planks > 4 Sticks", "3 Planks+2 Sticks > Pickaxe", "2 Sand > 1 Glass", "Stick+Wood > 4 Torches", "2 Planks+2 Sticks > Hoe", "3 Wheat > 1 Bread", "6 Planks > Door", "8 Planks > Chest", "1 Pink log > 4 Pink wood", "6 Pink wood > Pink door", "4 Pink wood > 3 Fences"};
        const bool can[12] = {have[WOOD] > 0, have[PLANK] >= 2, !*v.pickaxe && have[PLANK] >= 3 && sticks >= 2, have[SAND] >= 2, sticks >= 1 && have[WOOD] >= 1, !*v.hoe && have[PLANK] >= 2 && sticks >= 2, wheat >= 3, have[PLANK] >= 6, have[PLANK] >= 8, have[LOGP] > 0, have[PLANKP] >= 6, have[PLANKP] >= 4};
        snprintf(s, sizeof(s), "Wood %d  Planks %d  Sticks %d  Wheat %d", have[WOOD], have[PLANK], sticks, wheat);
        text(s, 8, 68, 0.4f, dark);
        for (int i = 0; i < 12; i++) {
            int x = 4 + (i % 2) * 158, y = 82 + (i / 2) * 26;
            box(x, y, 155, 25, can[i] ? green : slot);
            text(recipes[i], x + 4, y + 7, 0.34f, white);
            if (!can[i] || !hitBox(x, y, 155, 25)) continue;
            down = false;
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
}
}
