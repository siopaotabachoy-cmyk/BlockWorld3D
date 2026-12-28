#pragma once
// Stand-in for the Giant Biscuits preview pictures: shows a plain panel.
// Replace with the real biscuitphotos.h if you have it.
const int BISCUIT_PHOTOS = 2;
static void loadBiscuitPhoto(C3D_Tex *tex, int n) {
    u16 *out = (u16 *)tex->data;
    u16 color = n ? 0xFF36 : 0xFE5B; // cream or pink, so the arrows still do something
    for (int i = 0; i < tex->width * tex->height; i++) out[i] = color;
    C3D_TexFlush(tex);
}
