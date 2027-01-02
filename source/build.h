// Saplings, ladders and stairs. Included by world.h just before blocked() (already inside namespace bw).
// Like rails and signs they are a RUG with a mark in "off", so old world saves stay as they are.
// Marks already taken: 1..3 rails, 10..13 signs, 20..23 frames, 30 anvil, 40..63 flags.
const int SAPOFF = 64, SAPSTAGES = 3; // 64..66
const int LADDEROFF = 70;             // + the side it faces
const int STAIROFF = 80;              // 80..83 wood, 84..87 stone, + the way you climb
const int CAKEOFF = 90, CAKESLICES = 7; // 90..96: how many slices are gone
// + the side it faces, for each of these
const int ROOFOFF = 132, PANEOFF = 136, SHUTOFF = 140, BOOKOFF = 144, LIGHTOFF = 148, AWNOFF = 152;
const int CHIMEOFF = 160, TEAOFF = 180, STANDOFF = 200; // + the side it faces
static const int BUILDDIR[4][2] = {{0, 1}, {1, 0}, {0, -1}, {-1, 0}};

static int rugMark(int x, int y, int z) {
    if (x < 0 || y < 0 || z < 0 || x >= W || y >= H || z >= D || map[x][y][z] != RUG) return 0;
    return off[x][y][z];
}
static bool isSapling(int m) { return m >= SAPOFF && m < SAPOFF + SAPSTAGES; }
static bool isLadder(int m) { return m >= LADDEROFF && m < LADDEROFF + 4; }
static bool isStair(int m) { return (m >= STAIROFF && m < STAIROFF + 8) || (m >= ROOFOFF && m < ROOFOFF + 4); }
static bool isCake(int m) { return m >= CAKEOFF && m < CAKEOFF + CAKESLICES; }
// is this point inside a stair? the low half is solid, and so is the back half of the top
static bool inStair(float px, float py, float pz) {
    const int x = (int)floorf(px), y = (int)floorf(py), z = (int)floorf(pz), m = rugMark(x, y, z);
    if (!isStair(m)) return false;
    const int d = (m - STAIROFF) % 4;
    return py - y < 0.5f || (px - x - 0.5f) * BUILDDIR[d][0] + (pz - z - 0.5f) * BUILDDIR[d][1] > 0;
}
// a window is a thin wall through the middle of its cell
static bool inPane(float px, float py, float pz) {
    const int x = (int)floorf(px), z = (int)floorf(pz), m = rugMark(x, (int)floorf(py), z);
    if (m < PANEOFF || m >= PANEOFF + 4) return false;
    const int d = m - PANEOFF;
    return fabsf((px - x - 0.5f) * BUILDDIR[d][0] + (pz - z - 0.5f) * BUILDDIR[d][1]) < 0.1f;
}
static bool ladderAt(float px, float py, float pz) {
    return isLadder(rugMark((int)floorf(px), (int)floorf(py), (int)floorf(pz)));
}
