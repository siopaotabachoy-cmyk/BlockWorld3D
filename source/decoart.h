#pragma once
// Textured shapes for the house decorations. x = right, z = front, measured from the middle of the block.
// Tiles: 56 plain, 57 cobble, 58 bricks, 114 smooth stone, 125 pale planks. The color tints the tile.
static void decoArt(Vtx *v, int &n, int max, int kind, float cx, float y, float cz, float s, float c, u8 lit, bool stacked) {
    auto box = [&](float x0, float y0, float z0, float x1, float y1, float z1, int tile, int r, int g, int b, bool glow = false) {
        const float lo[3] = {x0, y0, z0}, hi[3] = {x1, y1, z1};
        const int uv[6][2] = {{0, 0}, {1, 0}, {1, 1}, {0, 0}, {1, 1}, {0, 1}};
        for (int f = 0; f < 6; f++) {
            const int axis = f / 2, across = axis == 0 ? 2 : 0, up = axis == 1 ? 2 : 1;
            const int shade = glow ? 255 : axis == 1 ? (f & 1 ? 255 : 140) : axis == 0 ? 205 : 175;
            if (n + 6 > max) return;
            for (int q = 0; q < 6; q++) {
                float pt[3];
                pt[axis] = (f & 1) ? hi[axis] : lo[axis];
                pt[across] = uv[q][0] ? hi[across] : lo[across];
                pt[up] = uv[q][1] ? hi[up] : lo[up];
                // only the part of the picture that fits the face, so the pixels stay one size
                float a = pt[across] + 0.5f, h = up == 1 ? pt[1] : pt[2] + 0.5f;
                a = a < 0 ? 0 : a > 1 ? 1 : a;
                h = h < 0 ? 0 : h > 1 ? 1 : h;
                v[n++] = {cx + pt[2] * s + pt[0] * c, y + pt[1], cz + pt[2] * c - pt[0] * s,
                          (tile % 4 * 16 + 0.01f + a * 15.98f) / 64, 1 - (tile / 4 * 16 + 0.01f + (1 - h) * 15.98f) / 512,
                          (u8)(r * shade / 255), (u8)(g * shade / 255), (u8)(b * shade / 255), glow ? (u8)255 : lit};
            }
        }
    };
    auto flower = [&](float a, float h, float z, int r, int g, int b) { // stem, petals, yellow middle
        box(a - 0.012f, 0.90f, z - 0.012f, a + 0.012f, h, z + 0.012f, 56, 74, 128, 56);
        box(a - 0.065f, h, z - 0.025f, a + 0.065f, h + 0.05f, z + 0.025f, 56, r, g, b);
        box(a - 0.025f, h - 0.04f, z - 0.025f, a + 0.025f, h + 0.09f, z + 0.025f, 56, r, g, b);
        box(a - 0.022f, h + 0.003f, z + 0.025f, a + 0.022f, h + 0.047f, z + 0.04f, 56, 255, 214, 70);
    };
    if (kind == BRICKROOF) {
        for (int row = 0; row < 4; row++) {
            const float y0 = row * 0.25f, z0 = -0.5f + row * 0.25f;
            box(-0.5f, y0, z0, 0.5f, y0 + 0.17f, 0.5f, 125, 118, 66, 50); // wood under the tiles
            for (int i = 0; i < 4; i++) {                                 // separate tiles, staggered
                const float a = -0.5f + i * 0.25f, deep = (i + row) % 2 ? 0.035f : 0;
                const int t = (i * 7 + row * 5) % 4;
                box(a + 0.008f, y0 + 0.15f, z0 - 0.05f + deep, a + 0.242f, y0 + 0.25f, z0 + 0.27f, 58, 255 - t * 18, 235 - t * 22, 220 - t * 20);
            }
        }
    } else if (kind == FIREPLACE) {
        box(-0.50f, 0, -0.50f, 0.50f, 0.10f, 0.50f, 114, 220, 214, 206);     // stone hearth
        box(-0.50f, 0.10f, -0.50f, 0.50f, 0.72f, -0.30f, 58, 100, 84, 84);   // sooty back
        for (int e = -1; e <= 1; e += 2) {
            box(e * 0.37f - 0.13f, 0.10f, -0.30f, e * 0.37f + 0.13f, 0.72f, 0.30f, 58, 255, 238, 228);
            box(e * 0.37f - 0.13f, 0.10f, 0.30f, e * 0.37f + 0.13f, 0.18f, 0.35f, 57, 214, 208, 204);
            box(e * 0.19f - 0.05f, 0.62f, 0.20f, e * 0.19f + 0.05f, 0.72f, 0.30f, 58, 235, 215, 205); // arch corners
        }
        box(-0.50f, 0.72f, -0.50f, 0.50f, 0.86f, 0.32f, 58, 255, 238, 228);
        box(-0.50f, 0.86f, -0.50f, 0.50f, 0.93f, 0.48f, 125, 176, 124, 80);  // wooden mantel
        box(-0.38f, 0.93f, 0.16f, -0.31f, 1.03f, 0.23f, 56, 244, 232, 204);  // candle
        box(-0.36f, 1.03f, 0.18f, -0.33f, 1.08f, 0.21f, 56, 255, 190, 60, true);
        box(0.22f, 0.93f, 0.13f, 0.38f, 1.04f, 0.27f, 58, 230, 170, 150);    // little pot
        box(0.24f, 1.04f, 0.15f, 0.36f, 1.11f, 0.25f, 56, 90, 150, 70);
        box(-0.26f, 0.10f, -0.14f, 0.26f, 0.19f, -0.04f, 125, 130, 86, 52);  // logs
        box(-0.22f, 0.10f, 0.06f, 0.22f, 0.19f, 0.16f, 125, 112, 72, 44);
        for (int i = 0; i < 5; i++) box(-0.20f + i * 0.09f, 0.10f, -0.03f, -0.15f + i * 0.09f, 0.14f, 0.05f, 56, 255, i % 2 ? 150 : 96, 30, true);
    } else if (kind == CHIMNEY) {
        box(-0.28f, 0, -0.28f, 0.28f, 1.0f, 0.28f, 58, 255, 238, 228);
        for (int i = 0; i < 4; i++) // odd bricks that stick out
            box(i % 2 ? 0.04f : -0.24f, 0.12f + i * 0.2f, 0.28f, i % 2 ? 0.24f : -0.04f, 0.21f + i * 0.2f, 0.30f, 58, 214, 180, 170);
        if (!stacked) {
            box(-0.36f, 0.84f, -0.36f, 0.36f, 0.92f, 0.36f, 114, 196, 188, 180);
            box(-0.32f, 0.92f, -0.32f, 0.32f, 1.0f, 0.32f, 57, 190, 184, 180);
            for (int e = -1; e <= 1; e += 2) {
                box(e * 0.14f - 0.08f, 1.0f, -0.08f, e * 0.14f + 0.08f, 1.13f, 0.08f, 58, 235, 185, 160);
                box(e * 0.14f - 0.10f, 1.13f, -0.10f, e * 0.14f + 0.10f, 1.17f, 0.10f, 56, 70, 52, 48);
            }
        }
    } else if (kind == FLOWERBOX) {
        box(-0.43f, 0.68f, -0.50f, 0.43f, 0.86f, -0.24f, 125, 172, 112, 68);
        box(-0.46f, 0.86f, -0.50f, 0.46f, 0.91f, -0.21f, 125, 196, 138, 86); // rim
        for (int e = -1; e <= 1; e += 2) box(e * 0.30f - 0.03f, 0.54f, -0.50f, e * 0.30f + 0.03f, 0.68f, -0.40f, 56, 62, 44, 36);
        for (int i = 0; i < 7; i++) { // leaves, some spilling over the front
            const float a = -0.40f + i * 0.125f;
            box(a - 0.07f, 0.90f, -0.44f, a + 0.07f, 0.96f + (i % 3) * 0.025f, -0.24f, 56, 76 + i % 3 * 16, 136 + i % 2 * 22, 58);
            if (i % 2 == 0) box(a - 0.03f, 0.68f + (i % 4) * 0.05f, -0.21f, a + 0.03f, 0.90f, -0.18f, 56, 88, 144, 62);
        }
        flower(-0.31f, 1.03f, -0.34f, 232, 74, 104);
        flower(-0.12f, 1.11f, -0.40f, 250, 246, 240);
        flower(0.07f, 1.00f, -0.30f, 172, 128, 220);
        flower(0.30f, 1.08f, -0.36f, 244, 140, 166);
    } else if (kind == LATTICE) {
        box(-0.44f, 0.08f, -0.015f, 0.44f, 0.92f, 0.015f, 56, 255, 214, 136, true); // warm light inside
        for (int e = -1; e <= 1; e += 2) box(e * 0.45f - 0.05f, 0, -0.08f, e * 0.45f + 0.05f, 1, 0.08f, 125, 118, 78, 52);
        box(-0.50f, 0.92f, -0.09f, 0.50f, 1.0f, 0.09f, 125, 132, 88, 58);
        box(-0.50f, 0, -0.12f, 0.50f, 0.08f, 0.14f, 125, 168, 116, 76);               // sill
        box(-0.022f, 0.08f, -0.045f, 0.022f, 0.92f, 0.045f, 125, 104, 68, 46);
        for (int i = 1; i < 4; i++) box(-0.40f, 0.08f + i * 0.21f - 0.01f, -0.028f, 0.40f, 0.08f + i * 0.21f + 0.01f, 0.028f, 56, 66, 46, 36);
        for (int i = 0; i < 4; i++) { // small diamonds of lead
            const float a = i % 2 ? 0.21f : -0.21f, h = i / 2 ? 0.71f : 0.29f;
            box(a - 0.012f, h - 0.16f, -0.028f, a + 0.012f, h + 0.16f, 0.028f, 56, 66, 46, 36);
            box(a - 0.045f, h - 0.045f, -0.032f, a + 0.045f, h + 0.045f, 0.032f, 56, 66, 46, 36);
        }
    } else if (kind == SHUTTER) {
        box(-0.40f, 0.03f, -0.50f, 0.40f, 0.97f, -0.455f, 125, 62, 104, 88);
        for (int e = -1; e <= 1; e += 2) box(e * 0.355f - 0.065f, 0.02f, -0.455f, e * 0.355f + 0.065f, 0.98f, -0.40f, 125, 122, 186, 158);
        for (int i = 0; i < 3; i++) box(-0.29f, 0.02f + i * 0.43f, -0.455f, 0.29f, 0.12f + i * 0.43f, -0.40f, 125, 122, 186, 158);
        for (int i = 0; i < 8; i++)
            if (i != 3 && i != 4) box(-0.29f, 0.13f + i * 0.095f, -0.455f, 0.29f, 0.19f + i * 0.095f, -0.42f, 125, 106, 168, 142);
        for (int e = 0; e < 2; e++) box(-0.43f, 0.16f + e * 0.62f, -0.40f, -0.20f, 0.20f + e * 0.62f, -0.385f, 56, 46, 42, 44); // hinges
    } else if (kind == BOOKPILE) {
        static const u8 cover[3][3] = {{62, 112, 104}, {128, 72, 140}, {178, 66, 50}};
        for (int i = 0; i < 3; i++) {
            const float y0 = i * 0.17f, a = (i == 1 ? 0.07f : -0.03f * i) - 0.33f, b = a + 0.64f - 0.05f * i;
            const int r = cover[i][0], g = cover[i][1], bl = cover[i][2];
            box(a, y0, -0.28f, b, y0 + 0.035f, 0.27f, 56, r, g, bl);                  // covers
            box(a, y0 + 0.135f, -0.28f, b, y0 + 0.17f, 0.27f, 56, r, g, bl);
            box(a, y0 + 0.035f, -0.28f, a + 0.06f, y0 + 0.135f, 0.27f, 56, r, g, bl); // spine
            box(a + 0.06f, y0 + 0.035f, -0.25f, b - 0.025f, y0 + 0.135f, 0.245f, 125, 255, 246, 214); // pages
            box(a + 0.10f, y0, 0.27f, a + 0.13f, y0 + 0.17f, 0.276f, 56, 236, 190, 80);  // gold band
        }
        box(-0.08f, 0.51f, -0.06f, 0.02f, 0.63f, 0.04f, 56, 244, 232, 204); // candle on top
        box(-0.045f, 0.63f, -0.025f, -0.015f, 0.70f, 0.005f, 56, 255, 196, 64, true);
    } else if (kind == FAIRYLIGHTS) {
        for (int i = 0; i < 8; i++) { // a string that hangs in a curve
            const float a = -0.5f + i * 0.125f, mid = a + 0.0625f, h = 0.84f + 0.44f * mid * mid;
            box(a, h, -0.012f, a + 0.125f, h + 0.022f, 0.012f, 56, 74, 60, 40);
            if (i % 2) {
                box(mid - 0.012f, h - 0.06f, -0.012f, mid + 0.012f, h, 0.012f, 56, 74, 60, 40);
                box(mid - 0.04f, h - 0.085f, -0.04f, mid + 0.04f, h - 0.06f, 0.04f, 56, 96, 70, 40);
                box(mid - 0.055f, h - 0.19f, -0.055f, mid + 0.055f, h - 0.085f, 0.055f, 56, 255, 206, 104, true);
                box(mid - 0.028f, h - 0.16f, 0.055f, mid + 0.028f, h - 0.11f, 0.062f, 56, 255, 248, 214, true);
            } else {
                box(mid - 0.05f, h - 0.035f, 0.005f, mid + 0.03f, h + 0.015f, 0.04f, 56, 90, 150, 64);
                box(mid - 0.01f, h + 0.01f, -0.04f, mid + 0.05f, h + 0.06f, -0.005f, 56, 118, 176, 78);
            }
        }
    } else if (kind == AWNING) {
        for (int i = 0; i < 6; i++) {
            const float a = -0.5f + i / 6.0f, b = a + 1 / 6.0f;
            const int r = i % 2 ? 190 : 250, g = i % 2 ? 66 : 236, bl = i % 2 ? 60 : 208;
            for (int k = 0; k < 6; k++)
                box(a, 0.90f - k * 0.055f, -0.5f + k * 0.15f, b, 0.95f - k * 0.055f, -0.35f + k * 0.15f, 56, r, g, bl);
            box(a, 0.55f, 0.37f, b, 0.63f, 0.40f, 56, r, g, bl);                    // scalloped edge
            box(a + 0.04f, 0.50f, 0.37f, b - 0.04f, 0.55f, 0.40f, 56, r, g, bl);
        }
        for (int e = -1; e <= 1; e += 2) // wooden brackets
            for (int k = 0; k < 4; k++)
                box(e * 0.46f - 0.025f, 0.34f + k * 0.08f, -0.5f + k * 0.15f, e * 0.46f + 0.025f, 0.44f + k * 0.08f, -0.35f + k * 0.15f, 125, 118, 78, 52);
    }
}
