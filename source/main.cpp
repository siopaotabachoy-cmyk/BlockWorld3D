#include <3ds.h>
#include <citro2d.h>
#include <sys/stat.h>
#include <cstdio>
#include <cstring>
#include <ctime>
#include "world.h"
#include "mods.h"
#include "skin.h"

#define DIR "sdmc:/3ds/BlockWorld3D"
#define MAXW 32
#define RGB(r, g, b) C2D_Color32(r, g, b, 255)

struct World { char name[25]; char date[12]; int mode; unsigned seed; int diff; };
static World worlds[MAXW];
static int count = 0;
static C2D_TextBuf buf;

static void save() {
    FILE *f = fopen(DIR "/worlds.txt", "w");
    if (!f) return;
    for (int i = 0; i < count; i++)
        fprintf(f, "%d|%s|%u|%s\n", worlds[i].mode + (worlds[i].diff + 1) * 10, worlds[i].date, worlds[i].seed, worlds[i].name);
    fclose(f);
}
static void load() {
    FILE *f = fopen(DIR "/worlds.txt", "r");
    if (!f) return;
    char line[96];
    while (count < MAXW && fgets(line, sizeof(line), f)) {
        World &w = worlds[count];
        if (sscanf(line, "%d|%11[^|]|%u|%24[^\n]", &w.mode, w.date, &w.seed, w.name) == 4) {
            w.diff = w.mode >= 10 ? w.mode / 10 - 1 : 2; // old saves = Normal
            if (w.diff < 0 || w.diff > 3) w.diff = 2;
            w.mode %= 10;
            count++;
        }
    }
    fclose(f);
}

static void text(const char *s, float x, float y, float size, u32 color, bool center = false) {
    C2D_Text t;
    C2D_TextBufClear(buf);
    C2D_TextParse(&t, buf, s);
    C2D_TextOptimize(&t);
    C2D_DrawText(&t, C2D_WithColor | (center ? C2D_AlignCenter : C2D_AlignLeft), x, y, 0, size, size, color);
}
static void rect(float x, float y, float w, float h, u32 c) { C2D_DrawRectSolid(x, y, 0, w, h, c); }
static void button(float x, float y, float w, float h, u32 fill, u32 edge, const char *label, u32 ink = RGB(255, 255, 255)) {
    rect(x, y, w, h, edge);
    rect(x + 2, y + 2, w - 4, h - 4, fill);
    text(label, x + w / 2, y + h / 2 - 8, 0.55f, ink, true);
}
static bool hit(const touchPosition &t, int x, int y, int w, int h) {
    return t.px >= x && t.px < x + w && t.py >= y && t.py < y + h;
}

// Keyboard. Returns the button pressed: 0 = left, 1 = middle, 2 = right
static int ask(char *out, const char *hint, const char *left, const char *mid, const char *right) {
    SwkbdState kb;
    char typed[25];
    swkbdInit(&kb, SWKBD_TYPE_NORMAL, mid ? 3 : 2, 24);
    swkbdSetHintText(&kb, hint);
    swkbdSetInitialText(&kb, out);
    swkbdSetButton(&kb, SWKBD_BUTTON_LEFT, left, false);
    if (mid) swkbdSetButton(&kb, SWKBD_BUTTON_MIDDLE, mid, true);
    swkbdSetButton(&kb, SWKBD_BUTTON_RIGHT, right, true);
    SwkbdButton b = swkbdInputText(&kb, typed, sizeof(typed));
    if (b != SWKBD_BUTTON_LEFT && typed[0]) strcpy(out, typed);
    return b == SWKBD_BUTTON_RIGHT ? 2 : b == SWKBD_BUTTON_MIDDLE ? 1 : 0;
}
static void today(char *out) {
    time_t now = time(nullptr);
    strftime(out, 12, "%m/%d/%y", localtime(&now));
}
static int createWorld(const char *name, int mode, int diff) {
    if (count >= MAXW) return 0;
    memmove(worlds + 1, worlds, count * sizeof(World)); // newest first
    World &w = worlds[0];
    strcpy(w.name, name);
    today(w.date);
    w.mode = mode;
    w.diff = diff;
    w.seed = (unsigned)osGetTime();
    count++;
    save();
    return 1;
}
static void editWorld(int i) {
    char name[25];
    strcpy(name, worlds[i].name);
    int b = ask(name, "Rename or delete", "Cancel", "Delete", "Rename");
    if (b == 2) strcpy(worlds[i].name, name);
    if (b == 1) {
        char yes[25] = "";
        if (ask(yes, "Delete this world for good?", "No", nullptr, "Delete") != 2) return;
        memmove(worlds + i, worlds + i + 1, (count - i - 1) * sizeof(World));
        count--;
    }
    if (b) save();
}

// 5x7 block letters
static const char *glyph(char c) {
    switch (c) {
        case 'B': return "11110100011000111110100011000111110";
        case 'L': return "10000100001000010000100001000011111";
        case 'O': return "01110100011000110001100011000101110";
        case 'C': return "01111100001000010000100001000001111";
        case 'K': return "10001100101010011000101001001010001";
        case 'W': return "10001100011000110101101011010101010";
        case 'R': return "11110100011000111110101001001010001";
        case 'D': return "11110100011000110001100011000111110";
    }
    return nullptr;
}
static void title(const char *s, float x, float y, float px, u32 color) {
    for (; *s; s++, x += 6 * px) {
        const char *g = glyph(*s);
        if (!g) continue;
        for (int i = 0; i < 35; i++)
            if (g[i] == '1') rect(x + (i % 5) * px, y + (i / 5) * px, px, px, color);
    }
}
// Sunset scene with cherry trees, drawn on the top screen
static void tree(float x, float y) {
    rect(x - 3, y, 6, 20, RGB(70, 45, 45));
    rect(x - 16, y - 8, 32, 12, RGB(170, 120, 190));
    rect(x - 10, y - 16, 20, 10, RGB(195, 145, 215));
}
static void scene() {
    u32 sky = RGB(80, 92, 150), orange = RGB(230, 110, 55);
    C2D_DrawRectangle(0, 0, 0, 400, 140, sky, sky, orange, orange);
    rect(0, 140, 400, 100, RGB(45, 65, 40));
    rect(20, 92, 40, 40, RGB(255, 240, 170));                     // sun
    rect(260, 22, 56, 9, RGB(170, 170, 185));                     // clouds
    rect(300, 34, 80, 9, RGB(150, 150, 170));
    for (int i = 0; i < 10; i++) {                                 // hills on both sides
        rect(i * 14, 120 + i * 5, 14, 120, RGB(40, 58, 42));
        rect(386 - i * 14, 100 + i * 7, 14, 140, RGB(52, 62, 44));
    }
    tree(30, 108); tree(92, 134); tree(300, 122); tree(372, 90);
    rect(0, 185, 400, 55, RGB(70, 105, 50));
    for (int i = 0; i < 40; i++) {                                 // fallen petals
        float x = (i * 73) % 396, y = 188 + (i * 29) % 48;
        rect(x, y, 4, 4, RGB(240, 165, 210));
    }
    // your character
    text("Player", 340, 98, 0.5f, RGB(255, 255, 255), true);
    drawSkin(340, 114, 1);
}

int main() {
    gfxInitDefault();
    C3D_Init(C3D_DEFAULT_CMDBUF_SIZE);
    C2D_Init(C2D_DEFAULT_MAX_OBJECTS);
    C2D_Prepare();
    C3D_RenderTarget *top = C2D_CreateScreenTarget(GFX_TOP, GFX_LEFT);
    C3D_RenderTarget *bottom = C2D_CreateScreenTarget(GFX_BOTTOM, GFX_LEFT);
    buf = C2D_TextBufNew(512);
    mkdir("sdmc:/3ds", 0777);
    mkdir(DIR, 0777);
    mkdir(DIR "/mods", 0777);
    load();
    loadSkin();

    const u32 pink = RGB(255, 214, 220),
              dark = RGB(120, 85, 80), white = RGB(255, 255, 255), panel = RGB(50, 50, 55),
              row = RGB(75, 75, 80), green = RGB(40, 140, 30), grey = RGB(190, 190, 195);
    const char *menu[6] = {"Play", "Settings", "Mods", "Help", "?", "Dressing Room"};
    const int mx[6] = {40, 40, 40, 8, 96, 178}, my[6] = {14, 76, 138, 196, 196, 196},
              mw[6] = {240, 240, 240, 80, 34, 134}, mh[6] = {54, 54, 48, 36, 36, 36};
    bool inWorlds = false;
    int sel = 0, cur = 0, tab = 0, frame = 0;
    const char *message = "";
    bool creating = false;
    char newName[25] = "My World";
    int newMode = 2, newDiff = 2;
    const char *diffs[4] = {"Peaceful", "Easy", "Normal", "Hard"};

    while (aptMainLoop()) {
        hidScanInput();
        u32 down = hidKeysDown();
        touchPosition t = {};
        if (down & KEY_TOUCH) hidTouchRead(&t);
        bool touched = down & KEY_TOUCH;

        if (!inWorlds) {
            int pick = -1;
            if (down & (KEY_DOWN | KEY_RIGHT)) sel = (sel + 1) % 6;
            if (down & (KEY_UP | KEY_LEFT)) sel = (sel + 5) % 6;
            if (down & KEY_A) pick = sel;
            for (int i = 0; touched && i < 6; i++)
                if (hit(t, mx[i], my[i], mw[i], mh[i])) sel = pick = i;
            if (down & KEY_START) break;
            if (pick == 0) { inWorlds = true; tab = 0; message = ""; }
            if (pick == 1) message = "Settings: coming soon";
            if (pick == 2) { runModMaker(top, bottom); message = ""; }
            if (pick == 3) message = "Open Play, then tap a world";
            if (pick == 4) message = "Press START to quit";
            if (pick == 5) { runSkinEditor(top, bottom); message = ""; }
        } else if (creating) {
            if ((down & KEY_B) || (touched && hit(t, 4, 4, 32, 28))) creating = false;
            if ((down & KEY_Y) || (touched && hit(t, 8, 50, 304, 30)))
                ask(newName, "World name", "Cancel", nullptr, "OK");
            if (down & KEY_X) newMode = 3 - newMode;
            if (touched && hit(t, 8, 98, 150, 30)) newMode = 2;
            if (touched && hit(t, 162, 98, 150, 30)) newMode = 1;
            if ((down & KEY_LEFT) && newDiff > 0) newDiff--;
            if ((down & KEY_RIGHT) && newDiff < 3) newDiff++;
            for (int i = 0; touched && i < 4; i++)
                if (hit(t, 8 + i * 77, 146, 73, 30)) newDiff = i;
            if (creating && ((down & KEY_A) || (touched && hit(t, 8, 200, 304, 36)))) {
                if (createWorld(newName, newMode, newDiff)) { cur = 0; message = "World created!"; }
                creating = false;
            }
        } else {
            int first = cur < 3 ? 0 : cur - 2;
            if ((down & KEY_B) || (touched && hit(t, 284, 4, 32, 28))) { inWorlds = false; message = ""; }
            for (int i = 0; touched && i < 1; i++)
                if (hit(t, 4 + i * 92, 4, 90, 28)) tab = i;
            if (inWorlds && tab == 0) {
                if ((down & KEY_DOWN) && cur + 1 < count) cur++;
                if ((down & KEY_UP) && cur > 0) cur--;
                int open = -1, edit = -1;
                bool create = (down & KEY_X) || (touched && hit(t, 8, 38, 304, 40));
                if (count && (down & KEY_A)) open = cur;
                if (count && (down & KEY_Y)) edit = cur;
                for (int i = 0; touched && i < 3 && first + i < count; i++) {
                    if (hit(t, 8, 84 + i * 46, 262, 44)) open = cur = first + i;
                    if (hit(t, 272, 84 + i * 46, 40, 44)) edit = cur = first + i;
                }
                if (create) {
                    if (count >= MAXW) message = "World list is full";
                    else { creating = true; strcpy(newName, "My World"); newMode = 2; newDiff = 2; message = ""; }
                }
                else if (edit >= 0) { editWorld(edit); if (cur >= count && cur > 0) cur--; }
                else if (open >= 0) runWorld(worlds[open].seed, worlds[open].mode, top, bottom);
            }
        }

        frame++;
        float bob = (frame / 30) % 2 ? 3 : 0;
        char s[64];

        C3D_FrameBegin(C3D_FRAME_SYNCDRAW);
        C2D_TargetClear(top, pink);
        C2D_SceneBegin(top);
        scene();
        title("BLOCKWORLD", 23, 31, 6, RGB(30, 25, 30));
        title("BLOCKWORLD", 20, 28, 6, RGB(215, 210, 205));
        text("Now with cherry trees!", 270, 74 + bob / 2, 0.5f, RGB(255, 255, 40), true);
        if (*message) text(message, 160, 214, 0.55f, white, true);
        text("v0.3", 370, 220, 0.5f, white, true);

        C2D_TargetClear(bottom, inWorlds ? panel : RGB(55, 85, 45));
        C2D_SceneBegin(bottom);
        if (!inWorlds) {
            for (int i = 0; i < 6; i++)
                button(mx[i], my[i], mw[i], mh[i], i == 2 ? RGB(60, 60, 110) : RGB(198, 198, 198),
                       i == sel ? white : RGB(35, 35, 35), menu[i], i == 2 ? RGB(255, 245, 190) : RGB(75, 75, 75));
        } else if (creating) {
            button(4, 4, 32, 28, row, dark, "<");
            text("Create New World", 160, 10, 0.6f, white, true);
            text("World name", 8, 35, 0.45f, white);
            rect(8, 50, 304, 30, grey);
            rect(10, 52, 300, 26, RGB(30, 30, 34));
            text(newName, 18, 57, 0.55f, white);
            text("Game mode", 8, 83, 0.45f, white);
            button(8, 98, 150, 30, newMode == 2 ? green : grey, dark, "Survival", newMode == 2 ? white : dark);
            button(162, 98, 150, 30, newMode == 1 ? green : grey, dark, "Creative", newMode == 1 ? white : dark);
            text("Difficulty", 8, 131, 0.45f, white);
            for (int i = 0; i < 4; i++)
                button(8 + i * 77, 146, 73, 30, i == newDiff ? green : grey, dark, diffs[i], i == newDiff ? white : dark);
            text(newMode == 2 ? "Collect, craft and survive." : "Build freely with any block.", 160, 180, 0.45f, grey, true);
            button(8, 200, 304, 36, green, white, "CREATE");
        } else {
            snprintf(s, sizeof(s), "Worlds %d", count);
            const char *tabs[3] = {s, "Friends", "Servers"};
            for (int i = 0; i < 1; i++) button(4 + i * 92, 4, 90, 28, i == tab ? grey : row, dark, tabs[i]);
            button(284, 4, 32, 28, row, dark, "X");
            if (tab == 0) {
                button(8, 38, 304, 40, green, white, "Create New");
                int first = cur < 3 ? 0 : cur - 2;
                if (!count) text("No worlds yet. Tap Create New!", 160, 130, 0.55f, grey, true);
                for (int i = 0; i < 3 && first + i < count; i++) {
                    const World &w = worlds[first + i];
                    float y = 84 + i * 46;
                    rect(8, y, 262, 44, first + i == cur ? white : dark);
                    rect(10, y + 2, 258, 40, row);
                    rect(14, y + 6, 40, 12, RGB(120, 190, 255));   // little world picture
                    rect(14, y + 18, 40, 8, RGB(90, 170, 60));
                    rect(14, y + 26, 40, 12, RGB(130, 90, 60));
                    text(w.name, 62, y + 4, 0.52f, white);
                    text(w.mode == 2 ? "Survival" : "Creative", 62, y + 22, 0.45f, grey);
                    text(w.date, 210, y + 22, 0.45f, grey);
                    button(272, y, 40, 44, row, grey, "Edit");
                }
            } else {
                text(tab == 1 ? "Friends: not made yet" : "Servers: not made yet", 160, 120, 0.6f, grey, true);
            }
        }
        C3D_FrameEnd(0);
    }

    C2D_TextBufDelete(buf);
    C2D_Fini();
    C3D_Fini();
    gfxExit();
    return 0;
}
