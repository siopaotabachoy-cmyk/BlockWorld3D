#pragma once
// The game's cute buttons and pixel letters, shared by every menu
#include <3ds.h>
#include <citro2d.h>
#include <cctype>
#include <cmath>
#include <cstring>

#define UI_RGB(r, g, b) C2D_Color32(r, g, b, 255)
static void uiRect(float x, float y, float w, float h, u32 c) { C2D_DrawRectSolid(x, y, 0, w, h, c); }
static void pill(float x, float y, float w, float h, u32 c) { // rounded box
    uiRect(x + 4, y, w - 8, h, c);
    uiRect(x + 2, y + 1, w - 4, h - 2, c);
    uiRect(x + 1, y + 2, w - 2, h - 4, c);
    uiRect(x, y + 4, w, h - 8, c);
}
static void blossom(float x, float y) {
    const u32 petal = UI_RGB(255, 182, 210);
    uiRect(x + 3, y, 4, 4, petal); uiRect(x, y + 3, 4, 4, petal); uiRect(x + 6, y + 3, 4, 4, petal); uiRect(x + 3, y + 6, 4, 4, petal);
    uiRect(x + 3, y + 3, 4, 4, UI_RGB(255, 220, 90));
}
// pixel letters, 5 x 7, one number per row
static const struct { char c; u8 row[7]; } menuFont[] = {
    {'A', {14,17,17,31,17,17,17}},
    {'B', {30,17,17,30,17,17,30}},
    {'C', {14,17,16,16,16,17,14}},
    {'D', {30,17,17,17,17,17,30}},
    {'E', {31,16,16,30,16,16,31}},
    {'F', {31,16,16,30,16,16,16}},
    {'G', {14,17,16,23,17,17,14}},
    {'H', {17,17,17,31,17,17,17}},
    {'I', {14,4,4,4,4,4,14}},
    {'J', {7,2,2,2,2,18,12}},
    {'K', {17,18,20,24,20,18,17}},
    {'L', {16,16,16,16,16,16,31}},
    {'M', {17,27,21,21,17,17,17}},
    {'N', {17,25,21,19,17,17,17}},
    {'O', {14,17,17,17,17,17,14}},
    {'P', {30,17,17,30,16,16,16}},
    {'Q', {14,17,17,17,21,18,13}},
    {'R', {30,17,17,30,20,18,17}},
    {'S', {15,16,16,14,1,1,30}},
    {'T', {31,4,4,4,4,4,4}},
    {'U', {17,17,17,17,17,17,14}},
    {'V', {17,17,17,17,17,10,4}},
    {'W', {17,17,17,21,21,21,10}},
    {'X', {17,17,10,4,10,17,17}},
    {'Y', {17,17,10,4,4,4,4}},
    {'Z', {31,1,2,4,8,16,31}},
    {'-', {0,0,0,14,0,0,0}},
    {'?', {14,17,1,2,4,0,4}},
    {'!', {4,4,4,4,4,0,4}},
    {',', {0,0,0,0,0,4,8}},
    {'.', {0,0,0,0,0,0,4}},
    {'0', {14,17,19,21,25,17,14}},
    {'3', {30,1,1,14,1,1,30}},
    {'1', {4,12,4,4,4,4,14}},
    {'2', {14,17,1,2,4,8,31}},
    {'4', {2,6,10,18,31,2,2}},
    {'5', {31,16,30,1,1,17,14}},
    {'6', {14,16,16,30,17,17,14}},
    {'7', {31,1,2,4,8,8,8}},
    {'8', {14,17,17,14,17,17,14}},
    {'9', {14,17,17,15,1,1,14}},
    {':', {0,4,0,0,0,4,0}},
    {'/', {1,1,2,4,8,16,16}},
    {'(', {2,4,8,8,8,4,2}},
    {')', {8,4,2,2,2,4,8}},
    {'<', {2,4,8,16,8,4,2}},
    {'>', {8,4,2,1,2,4,8}},
    {'\'', {4,4,0,0,0,0,0}},
    {'+', {0,4,4,31,4,4,0}},
    {'_', {0,0,0,0,0,0,31}},
    {'&', {12,18,20,8,21,18,13}},
    {'%', {25,25,2,4,8,19,19}}};
// centered on cx. low = color of the bottom rows, most = how many letters fit
static void pixelText(const char *s, float cx, float y, float px, u32 color, u32 low = 0, int most = 99) {
    int len = strlen(s) < (size_t)most ? strlen(s) : most;
    float x = floorf(cx - (len * 7 - 2) * px / 2); // whole pixels stay crisp
    for (int i = 0; i < len; i++, x += 7 * px) {
        char c = toupper((unsigned char)s[i]);
        for (auto &g : menuFont) {
            if (g.c != c) continue;
            for (int r = 0; r < 7; r++)
                for (int k = 0; k < 5; k++)
                    if (g.row[r] & (16 >> k)) uiRect(x + k * px, y + r * px, px, px, low && r > 3 ? low : color);
        }
    }
}
// on = picked (gold). shift makes room for an icon
static void woodButton(float x, float y, float w, float h, bool on, const char *label, float shift = 0) {
    pill(x + 2, y + 3, w, h, C2D_Color32(30, 15, 25, 110));                    // shadow
    pill(x, y, w, h, on ? UI_RGB(255, 232, 130) : UI_RGB(74, 40, 34));          // border
    pill(x + 3, y + 3, w - 6, h - 6, on ? UI_RGB(150, 88, 50) : UI_RGB(122, 74, 48)); // bottom edge
    pill(x + 3, y + 3, w - 6, h - 9, on ? UI_RGB(232, 172, 108) : UI_RGB(188, 128, 82));
    uiRect(x + 7, y + 4, w - 14, 2, on ? UI_RGB(255, 222, 170) : UI_RGB(224, 170, 118)); // shine
    if (w > 60 && h >= 36) { blossom(x - 1, y - 2); blossom(x + w - 9, y + h - 9); }
    float cx = x + w / 2 + shift, ty = floorf(y + h / 2 - 4);
    int most = (int)(w - 4 - shift) / 7;
    pixelText(label, cx + 1, ty + 1, 1, UI_RGB(80, 40, 30), 0, most);
    pixelText(label, cx, ty, 1, UI_RGB(255, 248, 228), 0, most);
}
