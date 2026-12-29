#pragma once
// Chat box on the top screen, bottom left. Only chat and commands go here
#include <3ds.h>
#include <citro2d.h>
#include <cstdio>

namespace bw {
const int CHAT_LINES = 6;          // most lines shown at once
const u64 CHAT_MS = 8000;          // how long a line stays
const float CHAT_W = 240;          // box width (the screen is 400)
struct ChatLine { char text[64]; u32 color; u64 until; };
static ChatLine chatLines[CHAT_LINES]; // oldest first

static void chatClear() {
    for (auto &l : chatLines) l.until = 0;
}
static void chatAdd(const char *text, u32 color) {
    for (int i = 0; i + 1 < CHAT_LINES; i++) chatLines[i] = chatLines[i + 1];
    ChatLine &l = chatLines[CHAT_LINES - 1];
    snprintf(l.text, sizeof(l.text), "%s", text);
    l.color = color;
    l.until = osGetTime() + CHAT_MS;
}
static void chatDraw() {
    static C2D_TextBuf buf = nullptr;
    if (!buf) buf = C2D_TextBufNew(128);
    if (!buf) return;
    const u64 now = osGetTime();
    float y = 218; // the newest line is at the bottom, above the coordinates
    for (int i = CHAT_LINES - 1; i >= 0; i--) {
        const ChatLine &l = chatLines[i];
        if (l.until <= now) continue;
        y -= 14;
        C2D_Text t;
        C2D_TextBufClear(buf);
        C2D_TextParse(&t, buf, l.text);
        float size = 0.45f, wide = 0, tall = 0;
        C2D_TextGetDimensions(&t, size, size, &wide, &tall);
        const float across = wide > CHAT_W - 8 ? size * (CHAT_W - 8) / wide : size; // squeeze long lines
        C2D_DrawRectSolid(0, y, 0, CHAT_W, 14, C2D_Color32(0, 0, 0, 120));
        C2D_DrawText(&t, C2D_WithColor, 4, y, 0, across, size, l.color);
    }
}
}
