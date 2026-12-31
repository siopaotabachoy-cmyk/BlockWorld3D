#pragma once
// Sakura Katana add-on (by E-M#9328): with bare hands, L slashes. Include after guns.h
namespace bw {
#define KATANA_ON_FILE "sdmc:/3ds/BlockWorld3D/katana.on"
#define KATANA_OWN_FILE "sdmc:/3ds/BlockWorld3D/katana.own"
static bool katanaReady = false; // add-on on and hands empty, set every frame
static float katanaSwing = 0;    // slash and falling petals
static int katanaState = -1;     // -1 = not checked yet
static const u32 katanaSprite[256] = { // 0xRRGGBB, 0 = see-through
0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0x969696, 0x969696, 0x6B6B6B,
0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0x969696, 0xFFFFFF, 0xFFFFFF, 0x6B6B6B,
0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0x969696, 0xFFFFFF, 0xCDCCCC, 0x6B6B6B, 0,
0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0x969696, 0xEFEDED, 0xCDCCCC, 0x6B6B6B, 0, 0,
0, 0, 0, 0, 0, 0, 0, 0, 0, 0x969696, 0xFFFFFF, 0xCDCCCC, 0x6B6B6B, 0, 0, 0,
0, 0, 0, 0, 0, 0, 0, 0, 0x969696, 0xEFEDED, 0xD4D4D4, 0x6B6B6B, 0, 0, 0, 0,
0, 0, 0, 0, 0, 0, 0, 0x969696, 0xEFEDED, 0xCDCCCC, 0x6B6B6B, 0, 0, 0, 0, 0,
0, 0, 0, 0, 0, 0, 0x969696, 0xEFEDED, 0xD4D4D4, 0x6B6B6B, 0, 0, 0, 0, 0, 0,
0, 0, 0, 0xF5DAEF, 0xFCCBE7, 0x969696, 0xEFEDED, 0xD4D4D4, 0x6B6B6B, 0, 0, 0, 0, 0, 0, 0,
0, 0, 0, 0xFCCBE7, 0xF396CD, 0xEFEDED, 0xD4D4D4, 0x6B6B6B, 0, 0, 0, 0, 0, 0, 0, 0,
0, 0, 0, 0, 0xFCCBE7, 0xE563A3, 0x6B6B6B, 0, 0, 0, 0, 0, 0, 0, 0, 0,
0, 0, 0, 0xFCCBE7, 0xF396CD, 0xFCCBE7, 0xF396CD, 0xFCCBE7, 0, 0, 0, 0, 0, 0, 0, 0,
0, 0, 0x2A1515, 0xF5DAEF, 0xFCCBE7, 0, 0xFCCBE7, 0xF5DAEF, 0, 0, 0, 0, 0, 0, 0, 0,
0, 0x2A1515, 0xFCCBE7, 0x341F1F, 0x251212, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
0x2A1515, 0xFFBCE2, 0x341F1F, 0x251212, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
0x251212, 0x251212, 0x251212, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0};
static bool katanaOn() {
    if (katanaState < 0) katanaState = fileThere(KATANA_ON_FILE);
    return katanaState == 1;
}
static bool setKatana(bool on) {
    if (!setFile(KATANA_ON_FILE, on) && on) return false;
    katanaState = on;
    if (on) setGun(false); // both use empty hands, so only one at a time
    return true;
}
static void drawKatana(float dt) {
    katanaSwing = katanaSwing > dt ? katanaSwing - dt : 0;
    if (!katanaReady) return;
    const float k = katanaSwing / 0.3f, x = 275 - k * 130, y = 125 + k * 40, s = 8;
    for (int r = 0; r < 16; r++)
        for (int c = 0; c < 16; c++) {
            const u32 p = katanaSprite[r * 16 + c];
            if (p) C2D_DrawRectSolid(x + (15 - c) * s, y + r * s, 0, s, s, C2D_Color32(p >> 16, (p >> 8) & 255, p & 255, 255));
        }
    for (int i = 0; k > 0 && i < 10; i++) // sakura petals
        C2D_DrawCircleSolid(60 + i * 31, 80 + (i * 47) % 90 + (1 - k) * 40, 0, 2 + i % 3, C2D_Color32(250, 180, 210, (u8)(255 * k)));
}
}
