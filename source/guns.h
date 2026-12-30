#pragma once
// Actual Guns 2 add-on: with bare hands, L fires a golden pistol. Include after punchcat.h
namespace bw {
#define GUN_ON_FILE "sdmc:/3ds/BlockWorld3D/guns.on"
#define GUN_OWN_FILE "sdmc:/3ds/BlockWorld3D/guns.own"
static bool gunReady = false; // add-on on and hands empty, set every frame
static float gunKick = 0;     // recoil and muzzle flash
static bool fileThere(const char *path) {
    FILE *f = fopen(path, "rb");
    if (f) fclose(f);
    return f != nullptr;
}
static bool setFile(const char *path, bool on) {
    if (!on) return !remove(path);
    FILE *f = fopen(path, "wb");
    if (f) fclose(f);
    return f != nullptr;
}
static int gunState = -1; // -1 = not checked yet
static bool gunOn() {
    if (gunState < 0) gunState = fileThere(GUN_ON_FILE);
    return gunState == 1;
}
static bool setGun(bool on) {
    if (!setFile(GUN_ON_FILE, on) && on) return false;
    gunState = on;
    return true;
}
// golden pistol at the bottom right of the top screen
static void drawGun(float dt) {
    gunKick = gunKick > dt ? gunKick - dt : 0;
    if (!gunReady) return;
    const float k = gunKick * 80, x = 250 + k, y = 160 + k;
    const u32 line = C2D_Color32(60, 42, 8, 255), gold = C2D_Color32(232, 180, 40, 255), light = C2D_Color32(255, 225, 110, 255), skin = C2D_Color32(220, 165, 125, 255);
    auto box = [&](float bx, float by, float w, float h, u32 c) {
        C2D_DrawRectSolid(x + bx - 2, y + by - 2, 0, w + 4, h + 4, line);
        C2D_DrawRectSolid(x + bx, y + by, 0, w, h, c);
    };
    box(62, 34, 30, 46, gold);  // grip
    box(8, 8, 96, 24, gold);    // slide
    box(8, 8, 96, 6, light);
    box(58, 56, 52, 30, skin);  // hand
    if (gunKick > 0.14f) C2D_DrawCircleSolid(x, y + 18, 0, 12, C2D_Color32(255, 240, 150, 230));
}
}
