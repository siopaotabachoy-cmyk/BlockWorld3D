#pragma once
// Chest storage. Include after world.h has defined the bw world and playSfx()

namespace bw {
const int MAXCHEST = 16, CHEST_ITEMS = 64;
struct Chest { int pos; int n[CHEST_ITEMS]; }; // a slot with nothing in it is free
static Chest chests[MAXCHEST];

static bool chestEmpty(const Chest &c) {
    for (int i = 0; i < CHEST_ITEMS; i++)
        if (c.n[i]) return false;
    return true;
}
static Chest *findChest(int pos) {
    for (int i = 0; i < MAXCHEST; i++)
        if (chests[i].pos == pos && !chestEmpty(chests[i])) return &chests[i];
    return nullptr;
}
static void loadChests(const char *path) {
    memset(chests, 0, sizeof(chests));
    if (FILE *f = fopen(path, "rb")) {
        if (fread(chests, sizeof(chests), 1, f) != 1) memset(chests, 0, sizeof(chests));
        fclose(f);
    }
}
static void saveChests(const char *path) {
    if (FILE *f = fopen(path, "wb")) {
        fwrite(chests, sizeof(chests), 1, f);
        fclose(f);
    }
}
// tap an item to move all of it. bag[i] points at the player's count of item i
static void openChest(int pos, const char **names, int **bag, int items, C3D_RenderTarget *top, C3D_RenderTarget *bottom) {
    Chest *c = findChest(pos);
    for (int i = 0; !c && i < MAXCHEST; i++)
        if (chestEmpty(chests[i])) { c = &chests[i]; c->pos = pos; }
    if (!c) return;
    C2D_TextBuf tb = C2D_TextBufNew(256);
    auto text = [&](const char *s, float x, float y) {
        C2D_Text t;
        C2D_TextBufClear(tb);
        C2D_TextParse(&t, tb, s);
        C2D_DrawText(&t, C2D_WithColor, x, y, 0, 0.45f, 0.45f, C2D_Color32(255, 255, 255, 255));
    };
    int page[2] = {0, 0}; // 0 = bag, 1 = chest
    playSfx(SFX_PLACE);
    while (aptMainLoop()) {
        hidScanInput();
        u32 down = hidKeysDown();
        if (down & (KEY_B | KEY_START | KEY_SELECT)) break;
        touchPosition t = {};
        if (down & KEY_TOUCH) hidTouchRead(&t);
        if ((down & KEY_TOUCH) && t.py < 28 && t.px >= 260) break;

        int list[2][CHEST_ITEMS], count[2] = {0, 0};
        for (int i = 0; i < items; i++) {
            if (*bag[i] > 0) list[0][count[0]++] = i;
            if (c->n[i] > 0) list[1][count[1]++] = i;
        }
        for (int side = 0; side < 2; side++) {
            if (page[side] * 6 >= count[side]) page[side] = 0;
            int x = side * 160;
            if (!(down & KEY_TOUCH) || t.px < x || t.px >= x + 160) continue;
            if (t.py >= 214) page[side]++;
            else if (t.py >= 52 && t.py < 208) {
                int k = page[side] * 6 + (t.py - 52) / 26;
                if (k >= count[side]) continue;
                int i = list[side][k];
                if (side) { *bag[i] += c->n[i]; c->n[i] = 0; }
                else { c->n[i] += *bag[i]; *bag[i] = 0; }
                playSfx(SFX_PLACE);
            }
        }

        C3D_FrameBegin(C3D_FRAME_SYNCDRAW);
        C2D_TargetClear(top, C2D_Color32(70, 48, 34, 255));
        C2D_SceneBegin(top);
        text("CHEST", 176, 90);
        text("Tap an item to move it. B to close.", 90, 120);
        C2D_TargetClear(bottom, C2D_Color32(50, 50, 55, 255));
        C2D_SceneBegin(bottom);
        C2D_DrawRectSolid(260, 4, 0, 56, 22, C2D_Color32(150, 90, 100, 255));
        text("CLOSE", 268, 8);
        text("Your bag", 8, 32);
        text("In chest", 168, 32);
        for (int side = 0; side < 2; side++) {
            int x = side * 160 + 4;
            for (int k = page[side] * 6, row = 0; k < count[side] && row < 6; k++, row++) {
                int i = list[side][k];
                char s[32];
                snprintf(s, sizeof(s), "%s  %d", names[i], side ? c->n[i] : *bag[i]);
                C2D_DrawRectSolid(x, 52 + row * 26, 0, 152, 24, C2D_Color32(95, 95, 100, 255));
                text(s, x + 6, 57 + row * 26);
            }
            if (count[side] > 6) text("More >", x + 50, 217);
        }
        C3D_FrameEnd(0);
    }
    C2D_TextBufDelete(tb);
}
}
