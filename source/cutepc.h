#pragma once
// CutePC for 3DS, based on the Java mod "Cute Computers" by czandcraft (MIT license).
// Written again in C++: desktop, fishing pond and billiards. Include in main.cpp before runMarket
#include <ctime>

#define CUTEPC_FILE "sdmc:/3ds/BlockWorld3D/cutepc.bin"
const int CUTEPC_PRICE = 100, FISH_KINDS = 8;
static struct { int owned, coins, album; } pc; // album: one bit per fish ever caught

static void loadPc() {
    if (FILE *f = fopen(CUTEPC_FILE, "rb")) {
        if (fread(&pc, sizeof(pc), 1, f) != 1) memset(&pc, 0, sizeof(pc));
        fclose(f);
    }
}
static bool savePc() {
    FILE *f = fopen(CUTEPC_FILE, "wb");
    if (!f) return false;
    bool ok = fwrite(&pc, sizeof(pc), 1, f) == 1;
    return !fclose(f) && ok;
}
static void dot(float x, float y, float r, u32 c) { C2D_DrawCircleSolid(x, y, 0, r, c); }
static void pcBar(const char *title, float wide) { // the blue bar on top of every app
    rect(0, 0, wide, 20, RGB(52, 132, 214));
    pixelText(title, 70, 7, 1, RGB(255, 255, 255));
    char s[16];
    snprintf(s, sizeof(s), "%d", pc.coins);
    coin(wide - 62, 5);
    pixelText(s, wide - 28, 7, 1, RGB(255, 225, 120));
}
static void penguin(float x, float y) {
    dot(x, y, 17, RGB(44, 62, 128));
    dot(x, y + 7, 11, RGB(232, 232, 240));
    rect(x - 7, y - 6, 3, 4, RGB(20, 20, 30)); rect(x + 4, y - 6, 3, 4, RGB(20, 20, 30));
    rect(x - 2, y - 1, 5, 3, RGB(230, 150, 30));
    rect(x - 9, y - 21, 16, 6, RGB(50, 140, 230)); rect(x - 9, y - 16, 22, 2, RGB(50, 140, 230));
}
static void runFishing(C3D_RenderTarget *top, C3D_RenderTarget *bottom) {
    const char *fish[FISH_KINDS] = {"Minnow", "Goldfish", "Carp", "Frog", "Moon fish", "Star fish", "Glow eel", "Old boot"};
    const int value[FISH_KINDS] = {3, 8, 5, 6, 15, 20, 25, 1};
    int state = 0, frame = 0; // 0 = ready, 1 = waiting, 2 = biting
    u64 at = 0;
    char msg[48] = "Press A to cast";
    while (aptMainLoop()) {
        hidScanInput();
        u32 down = hidKeysDown();
        touchPosition t = {};
        if (down & KEY_TOUCH) hidTouchRead(&t);
        bool touched = down & KEY_TOUCH;
        if ((down & (KEY_B | KEY_START)) || (touched && hit(t, 0, 0, 40, 30))) break;
        time_t now = time(nullptr);
        int hour = localtime(&now)->tm_hour;
        bool night = hour >= 19 || hour < 6;
        u64 ms = osGetTime();
        bool press = (down & KEY_A) || (touched && hit(t, 60, 90, 200, 60));
        if (state == 1 && ms >= at) { state = 2; at = ms + 900; strcpy(msg, "A bite! Press A now!"); playSfx(SFX_PLACE); }
        else if (state == 2 && ms >= at) { state = 0; strcpy(msg, "It got away..."); }
        if (press) {
            if (state == 0) { state = 1; at = ms + 1500 + rand() % 3000; strcpy(msg, "Waiting..."); }
            else if (state == 1) { state = 0; strcpy(msg, "Too early!"); }
            else {
                int k = rand() % 100 < 8 ? 7 : night && rand() % 100 < 45 ? 4 + rand() % 3 : rand() % 4;
                pc.coins += value[k];
                pc.album |= 1 << k;
                snprintf(msg, sizeof(msg), "%s! +%d coins", fish[k], value[k]);
                if (!savePc()) strcpy(msg, "Could not save");
                playSfx(SFX_COIN);
                state = 0;
            }
        }
        C3D_FrameBegin(C3D_FRAME_SYNCDRAW);
        frame++;
        C2D_TargetClear(top, night ? RGB(30, 40, 90) : RGB(150, 205, 245));
        C2D_SceneBegin(top);
        for (int i = 0; i < 9; i++) dot(i * 52, 84, 26, RGB(40, 92, 74));
        rect(0, 90, 400, 150, night ? RGB(24, 56, 98) : RGB(60, 135, 200));
        for (int i = 0; i < 4; i++) dot(150 + i * 70 + sinf((frame + i * 40) * 0.02f) * 25, 115 + i * 30, 7, RGB(70, 150, 90));
        rect(0, 150, 110, 12, RGB(165, 112, 72));
        rect(18, 162, 8, 50, RGB(100, 62, 44)); rect(84, 162, 8, 50, RGB(100, 62, 44));
        penguin(60, 131);
        C2D_DrawLine(72, 140, RGB(120, 78, 50), 130, 80, RGB(120, 78, 50), 3, 0);
        if (state) {
            float by = 170 + (state == 2 ? (frame / 4 % 2) * 6 : sinf(frame * 0.08f) * 2);
            C2D_DrawLine(130, 80, RGB(230, 230, 230), 230, by, RGB(230, 230, 230), 1, 0);
            dot(230, by, 5, RGB(228, 60, 60));
        }
        pcBar("Fishing Pond", 400);
        note(msg, 200, 214);
        C2D_TargetClear(bottom, RGB(20, 58, 92));
        C2D_SceneBegin(bottom);
        woodButton(4, 4, 32, 22, false, "<");
        woodButton(60, 90, 200, 60, state == 2, state == 0 ? "Cast (A)" : "Reel (A)");
        pixelText(night ? "Night: moon fish" : "Day fish", 160, 60, 1, RGB(200, 215, 255));
        int got = 0;
        for (int i = 0; i < FISH_KINDS; i++) got += pc.album >> i & 1;
        char s[24];
        snprintf(s, sizeof(s), "Album: %d / %d", got, FISH_KINDS);
        pixelText(s, 160, 180, 2, RGB(255, 232, 130));
        C3D_FrameEnd(0);
    }
}
static void runBilliards(C3D_RenderTarget *top, C3D_RenderTarget *bottom) {
    struct Ball { float x, y, vx, vy; bool in; };
    const int N = 11;
    const float L = 20, R = 300, T = 44, Bt = 196, r = 5.5f;
    const u32 colors[N] = {RGB(255, 255, 255), RGB(248, 215, 70), RGB(70, 140, 225), RGB(228, 80, 75), RGB(155, 90, 205),
        RGB(245, 140, 35), RGB(80, 180, 90), RGB(165, 55, 55), RGB(40, 38, 45), RGB(240, 105, 170), RGB(75, 200, 180)};
    Ball b[N];
    float aim = 0, power = 0.6f;
    int shots = 25, score = 0;
    auto rack = [&]() {
        b[0] = {90, 120, 0, 0, false};
        for (int i = 1, col = 0; col < 4; col++)
            for (int row = 0; row <= col; row++, i++) b[i] = {205 + col * 10.0f, 120 + (row - col / 2.0f) * 11.5f, 0, 0, false};
        shots = 25; score = 0; aim = 0;
    };
    rack();
    while (aptMainLoop()) {
        hidScanInput();
        u32 down = hidKeysDown(), held = hidKeysHeld();
        touchPosition t = {};
        if (held & KEY_TOUCH) hidTouchRead(&t);
        if ((down & (KEY_B | KEY_START)) || ((down & KEY_TOUCH) && hit(t, 0, 0, 40, 30))) break;
        bool moving = false;
        int left = 0;
        for (int i = 0; i < N; i++) moving = moving || (!b[i].in && (b[i].vx || b[i].vy));
        for (int i = 1; i < N; i++) left += !b[i].in;
        bool over = !moving && (!left || !shots);
        if (!moving) {
            if (b[0].in) b[0] = {90, 120, 0, 0, false};
            if ((held & KEY_TOUCH) && hit(t, 8, 32, 304, 176)) aim = atan2f(t.py - b[0].y, t.px - b[0].x);
            if (held & KEY_LEFT) aim -= 0.012f;
            if (held & KEY_RIGHT) aim += 0.012f;
            if ((held & KEY_UP) && power < 1) power += 0.01f;
            if ((held & KEY_DOWN) && power > 0.15f) power -= 0.01f;
            if ((down & KEY_A) || ((down & KEY_TOUCH) && hit(t, 110, 212, 100, 26))) {
                if (over) rack();
                else {
                    b[0].vx = cosf(aim) * power * 9;
                    b[0].vy = sinf(aim) * power * 9;
                    shots--;
                    playSfx(SFX_PLACE);
                }
            }
        }
        for (int step = 0; step < 4; step++) {
            for (int i = 0; i < N; i++) {
                Ball &p = b[i];
                if (p.in) continue;
                p.x += p.vx / 4; p.y += p.vy / 4;
                for (int k = 0; k < 6; k++) {
                    float dx = p.x - (L + (k % 3) * (R - L) / 2), dy = p.y - (k < 3 ? T : Bt);
                    if (dx * dx + dy * dy < 110) {
                        p.in = true; p.vx = p.vy = 0;
                        if (i) { score += 10; pc.coins += 2; savePc(); playSfx(SFX_COIN); }
                        else if (score > 0) score -= 5;
                        break;
                    }
                }
                if (p.in) continue;
                if (p.x < L + r) { p.x = L + r; p.vx = fabsf(p.vx) * 0.9f; }
                if (p.x > R - r) { p.x = R - r; p.vx = -fabsf(p.vx) * 0.9f; }
                if (p.y < T + r) { p.y = T + r; p.vy = fabsf(p.vy) * 0.9f; }
                if (p.y > Bt - r) { p.y = Bt - r; p.vy = -fabsf(p.vy) * 0.9f; }
            }
            for (int i = 0; i < N; i++)
                for (int j = i + 1; j < N; j++) {
                    if (b[i].in || b[j].in) continue;
                    float dx = b[j].x - b[i].x, dy = b[j].y - b[i].y, d2 = dx * dx + dy * dy;
                    if (d2 >= 4 * r * r || d2 < 0.001f) continue;
                    float d = sqrtf(d2), nx = dx / d, ny = dy / d, push = (2 * r - d) / 2;
                    b[i].x -= nx * push; b[i].y -= ny * push; b[j].x += nx * push; b[j].y += ny * push;
                    float hitv = (b[i].vx - b[j].vx) * nx + (b[i].vy - b[j].vy) * ny;
                    if (hitv <= 0) continue;
                    b[i].vx -= hitv * nx; b[i].vy -= hitv * ny; b[j].vx += hitv * nx; b[j].vy += hitv * ny;
                }
        }
        for (Ball &p : b) {
            p.vx *= 0.985f; p.vy *= 0.985f;
            if (p.vx * p.vx + p.vy * p.vy < 0.01f) p.vx = p.vy = 0;
        }
        char s[32];
        C3D_FrameBegin(C3D_FRAME_SYNCDRAW);
        C2D_TargetClear(top, RGB(28, 22, 38));
        C2D_SceneBegin(top);
        pcBar("Billiards", 400);
        snprintf(s, sizeof(s), "Score: %d", score);
        pixelText(s, 200, 70, 3, RGB(255, 232, 130));
        snprintf(s, sizeof(s), "Shots: %d", shots);
        pixelText(s, 200, 110, 3, RGB(255, 255, 255));
        pixelText(!left ? "You cleared the table!" : "Touch to aim, A to shoot", 200, 170, 1, RGB(200, 215, 255));
        pixelText("Up / Down: power", 200, 185, 1, RGB(200, 215, 255));
        C2D_TargetClear(bottom, RGB(28, 22, 38));
        C2D_SceneBegin(bottom);
        woodButton(4, 4, 32, 22, false, "<");
        rect(L - 10, T - 10, R - L + 20, Bt - T + 20, RGB(140, 84, 50));
        rect(L, T, R - L, Bt - T, RGB(46, 139, 87));
        for (int k = 0; k < 6; k++) dot(L + (k % 3) * (R - L) / 2, k < 3 ? T : Bt, 9, RGB(18, 16, 14));
        if (!moving && !over && !b[0].in)
            for (int i = 2; i < 12; i++) {
                float x = b[0].x + cosf(aim) * i * 9, y = b[0].y + sinf(aim) * i * 9;
                if (x > L && x < R && y > T && y < Bt) rect(x, y, 2, 2, RGB(230, 245, 230));
            }
        for (int i = 0; i < N; i++)
            if (!b[i].in) dot(b[i].x, b[i].y, r, colors[i]);
        rect(8, 218, 90, 10, RGB(80, 50, 30));
        rect(8, 218, 90 * power, 10, RGB(255, 217, 100));
        woodButton(110, 212, 100, 24, true, over ? "Again (A)" : "Shoot (A)");
        C3D_FrameEnd(0);
    }
}
// the desktop: clock, timer and app icons
static void runCutePc(C3D_RenderTarget *top, C3D_RenderTarget *bottom) {
    int timer = 0, frame = 0; // seconds left
    bool running = false;
    u64 last = osGetTime();
    while (aptMainLoop()) {
        hidScanInput();
        u32 down = hidKeysDown();
        touchPosition t = {};
        if (down & KEY_TOUCH) hidTouchRead(&t);
        bool touched = down & KEY_TOUCH;
        if ((down & (KEY_B | KEY_START)) || (touched && hit(t, 0, 0, 40, 30))) break;
        if ((down & KEY_L) || (touched && hit(t, 40, 56, 100, 76))) { runFishing(top, bottom); continue; }
        if ((down & KEY_R) || (touched && hit(t, 180, 56, 100, 76))) { runBilliards(top, bottom); continue; }
        if (touched && hit(t, 8, 180, 70, 30)) timer += 60;
        if (touched && hit(t, 84, 180, 70, 30)) timer += 300;
        if (touched && hit(t, 160, 180, 70, 30) && timer) { running = !running; last = osGetTime(); }
        if (touched && hit(t, 236, 180, 76, 30)) { timer = 0; running = false; }
        while (running && osGetTime() - last >= 1000) {
            last += 1000;
            if (--timer <= 0) { timer = 0; running = false; playSfx(SFX_COIN); }
        }
        time_t now = time(nullptr);
        struct tm *d = localtime(&now);
        char s[32];
        C3D_FrameBegin(C3D_FRAME_SYNCDRAW);
        frame++;
        C2D_TargetClear(top, RGB(55, 160, 220));
        C2D_SceneBegin(top);
        for (int i = 0; i < 9; i++) dot((i * 97) % 400, 240 - (frame / 2 + i * 41) % 240, 6 + i % 3 * 4, C2D_Color32(255, 255, 255, 45));
        strftime(s, sizeof(s), "%H:%M", d);
        pixelText(s, 200, 70, 7, RGB(255, 255, 255));
        strftime(s, sizeof(s), "%m/%d/%Y", d);
        pixelText(s, 200, 135, 2, RGB(255, 255, 255));
        snprintf(s, sizeof(s), "Timer %d:%02d", timer / 60, timer % 60);
        pixelText(s, 200, 180, 3, RGB(255, 232, 130));
        pcBar("Cute OS", 400);
        C2D_TargetClear(bottom, RGB(55, 160, 220));
        C2D_SceneBegin(bottom);
        woodButton(4, 4, 32, 22, false, "<");
        card(40, 56, 100, 76, PLUM);
        penguin(90, 93);
        card(180, 56, 100, 76, PLUM);
        rect(196, 70, 68, 44, RGB(140, 84, 50)); rect(201, 75, 58, 34, RGB(46, 139, 87));
        dot(216, 92, 5, RGB(255, 255, 255)); dot(240, 92, 5, RGB(228, 80, 75)); dot(249, 86, 5, RGB(248, 215, 70));
        note("Fishing (L)", 90, 138);
        note("Billiards (R)", 230, 138);
        woodButton(8, 180, 70, 30, false, "+1 min");
        woodButton(84, 180, 70, 30, false, "+5 min");
        woodButton(160, 180, 70, 30, running, running ? "Pause" : "Start");
        woodButton(236, 180, 76, 30, false, "Reset");
        C3D_FrameEnd(0);
    }
}
// Market > Mods: buy once with diamonds, then open any time
static void runModShop(C3D_RenderTarget *top, C3D_RenderTarget *bottom) {
    const char *msg = "";
    int frame = 0;
    char s[24];
    while (aptMainLoop()) {
        hidScanInput();
        u32 down = hidKeysDown();
        touchPosition t = {};
        if (down & KEY_TOUCH) hidTouchRead(&t);
        bool touched = down & KEY_TOUCH;
        if ((down & (KEY_B | KEY_START)) || (touched && hit(t, 0, 0, 40, 30))) break;
        if ((down & KEY_A) || (touched && hit(t, 80, 188, 160, 36))) {
            if (pc.owned) { runCutePc(top, bottom); continue; }
            if (gems.diamonds < CUTEPC_PRICE) msg = "Not enough diamonds. Go mine!";
            else {
                gems.diamonds -= CUTEPC_PRICE;
                pc.owned = 1;
                if (savePc() && saveGems()) { playSfx(SFX_COIN); msg = "Bought! Press A to open"; }
                else { gems.diamonds += CUTEPC_PRICE; pc.owned = 0; savePc(); msg = "Could not save"; }
            }
        }
        C3D_FrameBegin(C3D_FRAME_SYNCDRAW);
        frame++;
        C2D_TargetClear(top, PINK);
        C2D_SceneBegin(top);
        scene(frame);
        heading("CUTE PC", 200, 16, 4);
        card(90, 60, 220, 130, PLUM);
        rect(150, 74, 100, 66, RGB(70, 60, 90)); rect(155, 79, 90, 56, RGB(55, 160, 220));
        penguin(200, 112);
        rect(188, 140, 24, 8, RGB(70, 60, 90)); rect(170, 148, 60, 5, RGB(70, 60, 90));
        pixelText("Desktop, fishing, billiards", 200, 162, 1, PLUM);
        pixelText("Based on Cute Computers", 200, 175, 1, RGB(160, 100, 120));
        note(msg, 200, 206);
        C2D_TargetClear(bottom, PINK);
        C2D_SceneBegin(bottom);
        scene(frame, 40);
        woodButton(4, 4, 30, 22, false, "<");
        heading("MODS", 134, 8, 2);
        card(232, 3, 84, 24, PLUM);
        gem(241, 11);
        snprintf(s, sizeof(s), "%d", gems.diamonds);
        pixelText(s, 282, 11, 1, PLUM);
        card(8, 60, 304, 70, GOLD);
        pixelText("Cute PC", 160, 72, 2, PLUM);
        if (pc.owned) tag(132, 104, 56, "Owned", LEAFGREEN);
        else {
            gem(140, 107);
            snprintf(s, sizeof(s), "%d", CUTEPC_PRICE);
            pixelText(s, 170, 104, 2, PLUM);
        }
        woodButton(80, 188, 160, 36, true, pc.owned ? "Open (A)" : "Buy (A)");
        C3D_FrameEnd(0);
    }
}
