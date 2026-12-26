#include <3ds.h>
#include <citro2d.h>
#include <sys/stat.h>
#include <cstdio>
#include <cstring>
#include <ctime>
#include "world.h"
#include "mods.h"
#include "skin.h"
#include "music.h"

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
// Cozy evening scene made of textured blocks, drawn on the top screen
static void block(float x, float y, float s, u32 base, u32 light, u32 shade) {
    float p = s / 4;
    rect(x, y, s, s, base);
    rect(x + p, y + p, p, p, light);
    rect(x + 2 * p, y + 2 * p, p, p, shade);
    rect(x, y + 3 * p, p, p, shade);
}
static void grass(float x, float y) {
    block(x, y, 16, RGB(134, 92, 62), RGB(160, 115, 80), RGB(105, 70, 48));
    rect(x, y, 16, 5, RGB(112, 170, 72));
    rect(x + 4, y + 5, 4, 3, RGB(112, 170, 72));
    rect(x + 8, y, 4, 3, RGB(145, 198, 90));
}
static void tree(float x, float ground) {
    for (int i = 0; i < 3; i++)
        block(x - 6, ground - 12 * (i + 1), 12, RGB(100, 62, 52), RGB(125, 80, 66), RGB(75, 46, 40));
    const int leaf[10][2] = {{-2,3},{-1,3},{0,3},{1,3},{-2,4},{-1,4},{0,4},{1,4},{-1,5},{0,5}};
    for (auto &l : leaf)
        block(x + l[0] * 14, ground - l[1] * 14, 14, RGB(244, 160, 188), RGB(255, 200, 218), RGB(214, 118, 156));
}
static void cabin(float x, float ground) {
    for (int r = 0; r < 3; r++)
        for (int c = 0; c < 4; c++)
            block(x + c * 16, ground - 16 * (r + 1), 16, RGB(176, 124, 76), RGB(198, 146, 94), RGB(138, 94, 58));
    for (int r = 0; r < 3; r++)                                    // stepped roof
        rect(x - 8 + r * 10, ground - 58 - r * 10, 80 - r * 20, 10, r % 2 ? RGB(150, 62, 58) : RGB(128, 50, 50));
    rect(x + 8, ground - 26, 14, 26, RGB(92, 60, 42));             // door
    rect(x + 34, ground - 36, 20, 18, RGB(92, 60, 42));            // lit window
    rect(x + 36, ground - 34, 7, 14, RGB(255, 214, 110));
    rect(x + 45, ground - 34, 7, 14, RGB(255, 214, 110));
}
static void scene(int frame) {
    u32 sky = RGB(96, 112, 176), peach = RGB(255, 184, 128);
    C2D_DrawRectangle(0, 0, 0, 400, 176, sky, sky, peach, peach);
    rect(188, 116, 40, 40, RGB(255, 232, 165));                    // setting sun
    for (int i = 0; i < 25; i++) {                                 // far blocky hills
        float h = 20 + ((i < 12 ? 12 - i : i - 12) / 2) * 8;
        rect(i * 16, 176 - h, 16, h, RGB(92, 128, 104));
    }
    for (int i = 0; i < 25; i++) {                                 // ground blocks
        grass(i * 16, 176);
        for (int r = 1; r < 4; r++)
            block(i * 16, 176 + r * 16, 16, RGB(134 - r * 10, 92 - r * 7, 62 - r * 5), RGB(150, 108, 76), RGB(84, 56, 40));
    }
    cabin(22, 176);
    tree(132, 176);
    tree(278, 176);
    for (int i = 0; i < 18; i++) {                                 // drifting petals
        float x = (i * 73 + frame / 3) % 400, y = 80 + (i * 29 + frame / 4) % 96;
        rect(x, y, 3, 3, RGB(255, 196, 216));
    }
    text("Player", 340, 70, 0.5f, RGB(255, 255, 255), true);
    drawSkin(340, 88, 1);
}
static void woodButton(float x, float y, float w, float h, bool on, const char *label) {
    rect(x, y, w, h, on ? RGB(255, 224, 130) : RGB(72, 46, 32));
    rect(x + 3, y + 3, w - 6, h - 6, on ? RGB(198, 142, 88) : RGB(166, 116, 72));
    rect(x + 3, y + h / 2, w - 6, 1, RGB(132, 90, 56));            // plank seam
    rect(x + 6, y + 6, 3, 3, RGB(92, 60, 40));                     // nails
    rect(x + w - 9, y + h - 9, 3, 3, RGB(92, 60, 40));
    text(label, x + w / 2 + 1, y + h / 2 - 7, 0.55f, RGB(72, 46, 32), true);
    text(label, x + w / 2, y + h / 2 - 8, 0.55f, RGB(255, 244, 220), true);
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
    startMusic();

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
                else if (open >= 0) {
                    pauseMusic(true);
                    runWorld(worlds[open].seed, worlds[open].mode, top, bottom);
                    pauseMusic(false);
                }
            }
        }

        frame++;
        float bob = (frame / 30) % 2 ? 3 : 0;
        char s[64];

        C3D_FrameBegin(C3D_FRAME_SYNCDRAW);
        C2D_TargetClear(top, pink);
        C2D_SceneBegin(top);
        scene(frame);
        title("BLOCKWORLD", 23, 23, 6, RGB(92, 52, 44));
        title("BLOCKWORLD", 20, 20, 6, RGB(255, 236, 196));
        text("Home is where you build it", 200, 66 + bob / 3, 0.5f, RGB(255, 255, 255), true);
        if (*message) text(message, 160, 214, 0.55f, white, true);
        text("v0.3", 370, 220, 0.5f, white, true);

        C2D_TargetClear(bottom, inWorlds ? panel : RGB(64, 82, 62));
        C2D_SceneBegin(bottom);
        if (!inWorlds) {
            for (int i = 0; i < 6; i++)
                woodButton(mx[i], my[i], mw[i], mh[i], i == sel, menu[i]);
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

    stopMusic();
    C2D_TextBufDelete(buf);
    C2D_Fini();
    C3D_Fini();
    gfxExit();
    return 0;
}
