// 18 more blocks with their own 16x16 pictures. Include from world.h (inside namespace bw).
// Tiles 82..99 are the sides, 100..107 are the tops of the first eight.
const int MCTILE = 82, MCTOP = 100, MCCOUNT = 19, MCTOPS = 8;
static int mcTile(int tile, bool top) { return top && tile >= MCTILE && tile < MCTILE + MCTOPS ? tile - MCTILE + MCTOP : tile; }
static void mcPixel(int tile, int px, int py, int c[3]) {
    if (tile < MCTILE || tile > 127) return;
    const unsigned h = ((unsigned)(px + tile * 31) * 374761393u) ^ ((unsigned)(py + 7) * 668265263u);
    const int n = (int)(((h ^ (h >> 13)) * 1274126177u) >> 27) - 16; // -16..15 grain
    const int dx = abs(2 * px - 15), dy = abs(2 * py - 15), ring = (dx > dy ? dx : dy) / 2;
    unsigned q = (unsigned)(px / 2) * 374761393u + (unsigned)(py / 2) * 668265263u + (unsigned)tile * 2246822519u;
    q = (q ^ (q >> 13)) * 1274126177u;
    const int blob = (int)((q ^ (q >> 16)) & 255); // random 2x2 patches
    auto put = [&](int r, int g, int b, int grain = 2) {
        const int v[3] = {r + n / grain, g + n / grain, b + n / grain};
        for (int k = 0; k < 3; k++) c[k] = v[k] < 0 ? 0 : v[k] > 255 ? 255 : v[k];
    };
    switch (tile) {
        case 82: if ((px + (py / 3) % 2) % 4 == 0) put(150, 180, 50); else put(86, 130, 32); break; // melon
        case 100: if (ring % 3 == 2) put(140, 170, 46); else put(104, 142, 36); break;
        case 83: if (px % 5 == 0) put(176, 92, 16); else put(222, 132, 28); break; // pumpkin
        case 101: if (ring < 2) put(110, 120, 40); else if (px % 5 == 0 || py % 5 == 0) put(184, 100, 20); else put(218, 130, 30); break;
        case 84: if (py == 4 || py == 11) put(150, 60, 36); else if ((px * 3 + py / 5) % 4 == 0) put(166, 128, 22); else put(212, 174, 40); break; // hay
        case 102: if ((px / 4 + py / 4) % 2 == 0 && ring % 2 == 0) put(170, 132, 26); else put(208, 170, 44, 1); break;
        case 85: if (px % 5 == 2 && py % 4 == 1) put(220, 228, 170); else if (px % 5 == 2) put(60, 100, 36); else put(86, 134, 50); break; // cactus
        case 103: if (ring == 7) put(60, 100, 36); else if (ring % 3 == 0) put(150, 180, 100); else put(104, 150, 66); break;
        case 86: if (py == 2 || py == 13) put(70, 66, 62); else if (px % 4 == 0) put(84, 58, 32); else put(140, 102, 58); break; // barrel
        case 104: if (ring == 7) put(74, 52, 30); else if (ring >= 5) put(140, 102, 58); else if (px % 4 == 0) put(100, 72, 40); else put(166, 126, 74); break;
        case 87: if (ring == 7) put(60, 36, 26); else if (px % 3 == 0) put(100, 62, 44); else put(122, 78, 56); break; // jukebox
        case 105: if (py >= 7 && py <= 8 && px >= 3 && px <= 12) put(24, 20, 20); else if (ring == 7) put(60, 36, 26); else put(134, 88, 62); break;
        case 88: case 106: if (ring < 2 || ring == 4 || ring == 5) put(190, 46, 40); else put(232, 216, 196); break; // target
        case 89: if (px == 0 || px == 15 || px % 4 == 2) put(196, 190, 164); else put(228, 222, 198); break; // bone
        case 107: if (ring == 7) put(196, 190, 164); else if (ring < 3) put(170, 160, 132); else put(228, 222, 198); break;
        case 90: if (blob < 60 && (px + py) % 3) put(150, 140, 40); else put(212, 204, 80, 1); break; // sponge
        case 91: if (blob < 30) put(40, 210, 214); else if (blob < 90) put(16, 70, 82); else put(12, 32, 42); break; // sculk
        case 92: if ((px + blob / 40) % 6 == 0 || (py + blob / 50) % 7 == 0) put(240, 140, 30); else put(96, 40, 28); break; // magma
        case 93: if (ring == 7) put(120, 170, 168); else if (ring < 3 || (dx == dy && ring < 6)) put(246, 255, 252); else put(180, 220, 214); break; // sea lantern
        case 94: if (blob < 80) put(255, 224, 150); else if (blob < 180) put(244, 164, 70); else put(206, 104, 40); break; // shroomlight
        case 95: // note block, with a music note
            if (ring == 7) put(70, 44, 30);
            else if ((px == 9 && py >= 3 && py <= 11) || (px >= 9 && px <= 11 && py >= 3 && py <= 4) || (px >= 6 && px <= 9 && py >= 10 && py <= 12)) put(40, 24, 18);
            else put(138, 90, 62);
            break;
        case 96: { const int x = (px + (py / 4 % 2) * 3) % 6; if (py % 4 == 0 || x == 0) put(176, 100, 12); else put(240, 168, 40); break; } // honeycomb
        case 97: if (blob < 35 && (px + py) % 2 == 0) put(170, 70, 240); else if (blob < 70) put(56, 24, 90); else put(24, 16, 38); break; // crying obsidian
        case 98: if (ring == 2 || ring == 5) put(146, 104, 88); else if (blob < 90) put(76, 56, 52); else put(104, 78, 70); break; // ancient debris
        case 108: // redstone lamp, switched on
            if (ring == 7 || px == 7 || px == 8 || py == 7 || py == 8) put(120, 70, 40); else if (ring < 4) put(255, 232, 150); else put(236, 160, 70);
            break;
        case 109: if (py < 3) put(110, 78, 46); else if (px == 0 || px == 15 || py == 15) put(90, 62, 36); else if ((px >= 3 && px <= 6 && py >= 5 && py <= 11) || (px >= 10 && px <= 11 && py >= 5 && py <= 12)) put(70, 70, 74); else put(166, 126, 74); break; // crafting table
        case 110: if (px >= 4 && px <= 11 && py >= 9 && py <= 13) { if (py > 11) put(250, 140, 30); else put(36, 32, 32); } else if (ring == 7 || py == 5) put(84, 84, 88); else put(128, 128, 132); break; // furnace
        case 111: if (py < 4) put(176, 140, 90); else if (py == 4) put(60, 60, 60); else if (px >= 6 && px <= 9 && py < 9) put(150, 150, 156); else if (ring == 7) put(70, 70, 74); else put(116, 116, 120); break; // piston
        case 112: case 113: { // dispenser and observer faces
            const bool eye = tile == 113 && py >= 4 && py <= 6 && ((px >= 2 && px <= 5) || (px >= 10 && px <= 13));
            const bool mouth = tile == 112 ? (px - 8) * (px - 8) + (py - 10) * (py - 10) < 10 : py >= 10 && py <= 11 && px >= 5 && px <= 10;
            if (eye || mouth) put(30, 28, 30); else if (ring == 7) put(76, 76, 80); else put(122, 122, 126);
            break;
        }
        case 114: if (ring == 7) put(120, 120, 124); else put(168, 168, 170, 3); break; // smooth stone
        case 115: if (ring == 7 || ring == 4 || ring == 1) put(88, 88, 92); else put(140, 140, 144); break; // chiseled bricks
        case 116: if (py % 8 == 7 || px == (py / 8 ? 3 : 11) || (px == py + 2 && py < 7) || (px + py == 19 && py > 8)) put(70, 70, 74); else put(132, 132, 136); break; // cracked bricks
        case 117: if (py % 8 == 7 || px == (py / 8 ? 3 : 11)) put(180, 184, 130); else put(224, 228, 166); break; // end stone bricks
        case 118: if (ring < 2) put(70, 70, 80); else if (ring == 4 || ring == 7) put(100, 100, 110); else put(172, 172, 180); break; // lodestone
        case 119: if (ring == 7) put(24, 14, 38); else if (ring < 4) put(190, 90, 250); else put(56, 30, 90); break; // respawn anchor
        case 120: if (blob < 55) put(236, 228, 214); else put(192, 40, 36); break; // red mushroom
        case 121: if (blob < 70) put(132, 94, 66); else put(154, 114, 82); break; // brown mushroom
        case 122: if (py % 5 == 0) put(150, 130, 70); else if (blob < 90) put(44, 54, 30); else put(66, 78, 44); break; // dried kelp
        case 123: if (blob < 80) put(16, 100, 104); else if (blob < 200) put(24, 140, 138); else put(40, 180, 168); break; // warped wart
        case 124: if (blob < 80) put(100, 10, 16); else if (blob < 200) put(140, 20, 24); else put(180, 36, 34); break; // nether wart
        case 125: if (py % 4 == 3 || px == (py / 4 % 2 ? 4 : 12)) put(160, 160, 160); else put(236, 236, 236); break; // pale planks, tinted
        case 126: if (px % 4 == 0 || (px % 4 == 2 && py % 7 < 3)) put(150, 150, 150); else put(220, 220, 220); break; // pale bark, tinted
        case 127: if (ring == 7) put(190, 190, 190); else if (ring < 3) put(255, 255, 255); else put(230, 230, 230); break; // froglight, tinted
        case 99: // slime, with a face
            if (ring == 7) put(86, 170, 70);
            else if ((py >= 4 && py <= 6 && ((px >= 3 && px <= 5) || (px >= 10 && px <= 12))) || (px >= 8 && px <= 9 && py >= 10 && py <= 11)) put(52, 106, 44);
            else put(128, 208, 104, 3);
            break;
    }
}
