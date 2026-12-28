#pragma once
// Creative-style inventory with tabs. Include after pets.h
namespace bw {
struct Inv {
    int *have, *pick, *hunger, *sticks, *pickaxe, *hoe, *wheat, *bread;
    int *food[10]; bool creative; const char **names; const int (*rgb)[3];
    const float *pos; float yaw; char *msg; bool *open; int *hand, *handPick, *gear;
};
// cute extras. Tools are made once, treats are made one at a time and stack up
const int TREAT = 17; // item number of the first treat (see items.h)
struct Treat { int food, wheat, apple, leaf; const char *cost; };
static const Treat treats[8] = {{4,1,0,0,"1 Wheat"}, {7,2,0,0,"2 Wheat"}, {5,0,0,2,"2 Leaves"}, {7,2,0,0,"2 Wheat"},
                                {7,1,1,0,"1 Wheat, 1 Apple"}, {10,3,1,0,"3 Wheat, 1 Apple"}, {4,1,0,0,"1 Wheat"}, {5,0,1,0,"1 Apple"}};
static int invTab = 0, invPage = 0;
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
static const int foodValue[10] = {8, 8, 8, 8, 4, 4, 3, 3, 0, 0};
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
static bool placeable(int t) { return (t >= GRASS && t <= MICROWAVE && t != WATER) || t == DOOR || t == CHEST || t >= PLANKP; }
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
static void invMenu(Inv &v, C2D_TextBuf tb, bool down, int tx, int ty) {
    const u32 panel = C2D_Color32(255, 244, 224, 255), slot = C2D_Color32(255, 224, 228, 255),
              edge = C2D_Color32(224, 150, 166, 255), tabCol = C2D_Color32(255, 196, 208, 255),
              dark = C2D_Color32(120, 80, 70, 255), white = C2D_Color32(255, 255, 255, 255),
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
    rect(0, 40, 320, 200, C2D_Color32(196, 140, 140, 255));
    auto tabX = [](int i) { return i < 6 ? 2 + i * 40 : i == 6 ? 278 : 240; }; // search sits apart
    for (int i = 0; i < 8; i++) {
        if (hitBox(tabX(i), 40, 40, 30)) {
            invPage = invTab == i ? invPage + 1 : 0; // tap a tab again for the next page
            invTab = i;
            invNote = "";
            down = false;
        }
    }
    soft(2, 66, 316, 172, panel);
    for (int i = 0; i < 8; i++) {
        int x = tabX(i);
        soft(x + 1, i == invTab ? 41 : 44, 38, i == invTab ? 29 : 24, i == invTab ? panel : tabCol);
        if (i == 0) cube(x + 8, 43, brick);
        if (i == 1) icon(x + 8, 43, I_SWORD, steel, 3);
        if (i == 2) { rect(x + 7, 52, 26, 8, red); rect(x + 7, 49, 8, 4, white); rect(x + 7, 60, 3, 5, dark); rect(x + 30, 60, 3, 5, dark); }
        if (i == 3) icon(x + 8, 43, I_ROUND, red, 3);
        if (i == 4) icon(x + 8, 43, I_FACE, green, 3);
        if (i == 6) { // magnifying glass
            C2D_DrawCircleSolid(x + 17, 52, 0, 9, dark);
            C2D_DrawCircleSolid(x + 17, 52, 0, 7, C2D_Color32(150, 200, 255, 255));
            for (int k = 0; k < 5; k++) rect(x + 23 + k * 2, 58 + k * 2, 3, 3, dark);
        }
        if (i == 5) { cube(x + 8, 43, wood); rect(x + 14, 45, 12, 2, dark); }
        if (i == 7) { heart(x + 9, 49, red); heart(x + 21, 55, red); }
    }
    text(invTab == 6 ? "All" : invTabs[invTab], 9, 70, 0.45f, dark);
    auto flower = [&](float x, float y) { // cherry blossom
        const u32 petal = C2D_Color32(255, 140, 185, 255);
        rect(x + 3, y, 4, 4, petal); rect(x, y + 3, 4, 4, petal); rect(x + 6, y + 3, 4, 4, petal);
        rect(x + 3, y + 6, 4, 4, petal); rect(x + 3, y + 3, 4, 4, C2D_Color32(255, 220, 90, 255));
    };
    flower(303, 69); flower(290, 73); flower(276, 69);
    flower(307, 227); flower(295, 230);
    const int top = invTab == 6 ? 111 : 85, slots = invTab == 6 ? 27 : 36;
    if (invTab == 6) { // search bar
        soft(7, 85, 306, 23, edge);
        soft(9, 87, 302, 19, C2D_Color32(255, 253, 248, 255));
        text(*invQuery ? invQuery : "Tap to search...", 16, 90, 0.45f, dark);
        if (hitBox(7, 85, 306, 23)) invAskSearch = true;
    }
    rect(5, top - 2, 310, slots / 9 * 34 + 3, C2D_Color32(250, 226, 208, 255));
    // one slot of the grid. returns true when tapped
    auto cell = [&](int k, const char *name, bool selected) {
        int x = 7 + (k % 9) * 34, y = top + (k / 9) * 34;
        soft(x, y, 32, 32, selected ? C2D_Color32(255, 190, 70, 255) : edge);
        soft(x + 2, y + 2, 28, 27, selected ? C2D_Color32(255, 236, 170, 255) : slot);
        bool hit = hitBox(x, y, 33, 33);
        if (hit) invNote = name;
        return hit;
    };
    auto num = [&](int k, int count) {
        char n[12];
        snprintf(n, sizeof(n), "%d", count);
        float x = 9 + (k % 9) * 34, y = top + 20 + (k / 9) * 34;
        text(n, x + 1, y + 1, 0.4f, dark);
        text(n, x, y, 0.4f, white);
    };
    if (invTab == 7) { // cute extras: two rows of items
        int *have = v.have, *apple = v.food[4];
        for (int i = 0; i < 12; i++) {
            int item = 13 + i, k = i / 6 * 9 + i % 6;
            bool tap = cell(k, handNames[item], *v.hand == item);
            for (int p = 0; p < 256; p++) { // the item's own pixel art
                char c = itemArt[item][p / 16][p % 16];
                if (c == '.') continue;
                bool dk = c >= 'A' && c <= 'Z';
                const u8 *col = itemColors[c - (dk ? 'A' : 'a')];
                int d = dk ? 42 : 100;
                rect(11 + (i % 6) * 34 + (p % 16) * 1.5f, top + 4 + i / 6 * 34 + (p / 16) * 1.5f, 1.5f, 1.5f,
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
                if (*v.wheat >= tr.wheat && *apple >= tr.apple && have[LEAF] >= tr.leaf) {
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
    } else if (invTab != 5) {
        int *own[3] = {v.pickaxe, v.hoe, v.sticks};
        const char *tool[3] = {"Pickaxe", "Hoe", "Sticks"};
        const int pic[10] = {I_FISH, I_BREAD, I_ROUND, I_ROUND, I_ROUND, I_ROUND, I_ROUND, I_CARROT, I_ROUND, I_FISH};
        const int col[10][3] = {{200,130,60}, {210,160,70}, {190,140,80}, {160,90,40}, {215,40,40}, {130,190,90}, {230,60,40}, {240,130,30}, {190,150,90}, {120,170,200}};
        // everything this tab shows. kind: 0 block, 1 tool, 2 food, 3 mob
        struct Entry { int kind, id; const char *name; } list[TYPES + 40];
        int n = 0;
        auto add = [&](int kind, int id, const char *name, int tab) {
            if (invTab == tab || (invTab == 6 && matches(name, invQuery))) list[n++] = {kind, id, name};
        };
        for (int t = GRASS; t < TYPES; t++)
            if (placeable(t)) add(0, t, v.names[t], t >= BED && t <= MICROWAVE && !(t >= BIRCH && t <= REDWOOD) ? 2 : 0);
        for (int i = 0; i < 3; i++) add(1, i, tool[i], 1);
        for (int i = 0; i < 10; i++) add(2, i, foodNames[i], 3);
        for (int i = 0; i < PET_TYPES + CRITTERS; i++)
            if (i >= PET_TYPES || pets[i].count) add(3, i, i < PET_TYPES ? pets[i].name : critterNames[i - PET_TYPES], i < PET_TYPES && pets[i].still ? 2 : 4);
        if (invPage * slots >= n) invPage = 0;
        for (int k = 0; k < slots; k++) {
            int at = invPage * slots + k;
            if (at >= n) { cell(k, "", false); continue; }
            const Entry &e = list[at];
            int item = e.kind == 1 ? e.id : e.kind == 2 ? 3 + e.id : -1; // number in items.h
            bool tap = cell(k, e.name, *v.hand >= 0 ? item == *v.hand : e.kind == 0 && e.id == *v.pick);
            auto take = [&]() { // put it in your hand and close the menu
                *v.hand = item;
                *v.handPick = *v.pick;
                *v.open = false;
                snprintf(v.msg, 48, "Holding %s", e.name);
            };
            float x = 11.0f + (k % 9) * 34, y = top + 4.0f + (k / 9) * 34;
            if (e.kind == 0) {
                if (tap) {
                    *v.pick = e.id;
                    *v.hand = -1;
                    *v.open = false;
                    if (v.creative || v.have[e.id]) snprintf(v.msg, 48, "Holding %s", e.name);
                    else snprintf(v.msg, 48, "You have no %s yet", e.name);
                }
                cube(x, y - 2, v.rgb[e.id]);
                if (!v.creative) num(k, v.have[e.id]);
            } else if (e.kind == 1) {
                if (tap) {
                    if (v.creative && !*own[e.id]) *own[e.id] += e.id == 2 ? 8 : 1;
                    if (*own[e.id]) take();
                    else invNote = "Make it in the Crafting tab";
                }
                icon(x, y, I_PICK + e.id, steel, 3);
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
                const u8 *c = e.id < PET_TYPES ? nullptr : critterPal[critterParts[e.id - PET_TYPES][0].c];
                icon(x, y, I_FACE, c ? C2D_Color32(c[0], c[1], c[2], 255) : green, 3);
                if (!c) num(k, e.id + 1);
            }
        }
    } else {
        int *have = v.have, &sticks = *v.sticks, &wheat = *v.wheat;
        const char *recipes[12] = {"1 Wood > 4 Planks", "2 Planks > 4 Sticks", "3 Planks+2 Sticks > Pickaxe", "2 Sand > 1 Glass", "Stick+Wood > 4 Torches", "2 Planks+2 Sticks > Hoe", "3 Wheat > 1 Bread", "6 Planks > Door", "8 Planks > Chest", "1 Pink log > 4 Pink wood", "6 Pink wood > Pink door", "4 Pink wood > 3 Fences"};
        const bool can[12] = {have[WOOD] > 0, have[PLANK] >= 2, !*v.pickaxe && have[PLANK] >= 3 && sticks >= 2, have[SAND] >= 2, sticks >= 1 && have[WOOD] >= 1, !*v.hoe && have[PLANK] >= 2 && sticks >= 2, wheat >= 3, have[PLANK] >= 6, have[PLANK] >= 8, have[LOGP] > 0, have[PLANKP] >= 6, have[PLANKP] >= 4};
        const int out[12] = {PLANK, 0, 0, GLASS, TORCH, 0, 0, DOOR, CHEST, PLANKP, DOORP, FENCEP};
        for (int i = 0; i < 12; i++) {
            int x = 7 + (i % 2) * 154, y = 85 + (i / 2) * 23;
            soft(x, y, 152, 22, edge);
            soft(x + 2, y + 2, 148, 18, can[i] ? C2D_Color32(200, 232, 180, 255) : slot);
            if (out[i]) { // small block picture of what you get
                const int *c = v.rgb[out[i]];
                rect(x + 4, y + 4, 14, 5, shade(c, 100));
                rect(x + 4, y + 9, 14, 9, shade(c, 70));
            } else icon(x + 3, y + 3, i == 1 ? I_STICK : i == 2 ? I_PICK : i == 5 ? I_HOE : I_BREAD, i == 6 ? C2D_Color32(210, 160, 70, 255) : steel, 2);
            text(recipes[i], x + 22, y + 6, 0.32f, dark);
            if (!can[i] || !hitBox(x, y, 152, 22)) continue;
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
    if (invTab != 5) text(invNote, 9, 223, 0.45f, dark);
}
}
