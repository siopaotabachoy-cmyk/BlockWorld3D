#pragma once
// Mobs: fish and axolotls live in water, land animals by day, zombies, spiders, skeletons at night, slimes any time
// Hostile ones only in Survival and never on Peaceful (diff 0)
// Include after world.h has defined Vtx, blocked(), trace() and playSfx()

namespace bw {
enum { SLIME, ZOMBIE, SPIDER, SKELETON, PIG, SHEEP, COW, CHICKEN, FISH, BLUEFISH, AXOLOTL,
       ARMADILLO, CAMEL, CAT, WILDCAT, DONKEY, HORSE, MULE, BONEHORSE, FROG, BLOSSOMCOW, PARROT, RABBIT, TURTLE, SNOWMAN, MOSSBACK, HOPPER, FARMER, PEDDLER, BAT, MOTH, COD, SALMON, PUFFER, TADPOLE, SQUID, GLOWSQUID, CREEPER, IRONGOLEM, FOX, BEE, PANDA, DOLPHIN, LLAMA, GOAT, STRIDER, ALLAY, SNIFFER, MOOSHROOM, KINDS };
struct Mob { bool alive; int type; float x, y, z, vy, yaw, cool, hurt; int hp; float stride, headYaw, headTilt, lookYaw, lookTilt, peek; unsigned lost; float fuse, love, baby, rest; bool kept; u8 job; float anger, spit, carry; }; // job: 1 enchanter, 2 plain villager
// stride: how far into a step, 0 = standing. head: where the head points now, look: where it's turning to, peek: seconds left looking down
static const char *mobNames[KINDS] = {"slime", "zombie", "spider", "skeleton", "pig", "sheep", "cow", "chicken", "fish", "blue fish", "axolotl",
    "armadillo", "camel", "cat", "wild cat", "donkey", "horse", "mule", "skeleton horse", "frog", "blossom cow", "parrot", "rabbit", "turtle", "snowman", "mossback", "ember hopper", "farmer", "peddler", "bat", "lantern moth", "cod", "salmon", "pufferfish", "tadpole", "squid", "glow squid", "creeper", "iron golem", "fox", "bee", "panda", "dolphin", "llama", "goat", "strider", "allay", "sniffer", "mooshroom"};
static const char *mobDeaths[SKELETON + 1] = {"A slime got you", "A zombie got you", "A spider got you", "A skeleton got you"};
static const int mobHp[KINDS] = {4, 8, 6, 8, 6, 6, 8, 2, 2, 2, 4,
    6, 10, 4, 4, 8, 8, 8, 8, 3, 8, 3, 3, 8, 4, 10, 8, 8, 8, 2, 2, 2, 2, 3, 1, 5, 5, 10, 40, 5, 4, 10, 6, 8, 6, 8, 4, 10, 8};
static const float mobTall[KINDS] = {0.8f, 1.8f, 0.7f, 1.8f, 1.0f, 1.2f, 1.4f, 0.9f, 0.4f, 0.4f, 0.45f,
    0.52f, 1.9f, 0.72f, 0.72f, 1.8f, 1.68f, 1.78f, 1.64f, 0.44f, 1.33f, 0.67f, 0.74f, 0.42f, 1.82f, 1.02f, 1.24f, 1.9f, 1.9f, 0.55f, 0.56f, 0.32f, 0.34f, 0.44f, 0.25f, 0.68f, 0.68f, 1.7f, 2.6f, 0.75f, 0.6f, 1.22f, 0.74f, 2.05f, 1.55f, 1.5f, 0.72f, 1.45f, 1.65f};
static bool hostile(int type) { return type <= SKELETON || type == CREEPER; }
static bool swims(int type) { return (type >= FISH && type <= AXOLOTL) || (type >= COD && type <= GLOWSQUID) || type == DOLPHIN; }
static bool flies(int type) { return type == BAT || type == MOTH || type == BEE || type == ALLAY; }

// New mob shapes: x0 y0 z0 x1 y1 z1 (in blocks) and a color. +z is the front
// part: 0 stays still, 1-2 legs, 3-4 arms (they swing while walking, like your own character), 5 head
struct MobBox { float x0, y0, z0, x1, y1, z1; u8 r, g, b, part, art; }; // art: 1 + which picture in clothArt, 0 = one plain color
static const MobBox spiderBoxes[] = {
    {-.3f,.2f,-.55f, .3f,.6f,.05f, 55,45,55}, {-.24f,.22f,.05f, .24f,.55f,.45f, 75,60,70},
    {-.18f,.4f,.45f, -.06f,.5f,.47f, 255,40,40}, {.06f,.4f,.45f, .18f,.5f,.47f, 255,40,40},
    {-.65f,0,-.4f, -.55f,.4f,-.3f, 40,32,40}, {-.65f,0,-.1f, -.55f,.4f,0, 40,32,40}, {-.65f,0,.2f, -.55f,.4f,.3f, 40,32,40},
    {.55f,0,-.4f, .65f,.4f,-.3f, 40,32,40}, {.55f,0,-.1f, .65f,.4f,0, 40,32,40}, {.55f,0,.2f, .65f,.4f,.3f, 40,32,40},
    {-.6f,.34f,-.12f, .6f,.42f,.02f, 40,32,40}, {-.6f,.34f,.18f, .6f,.42f,.28f, 40,32,40}};
static const MobBox skeletonBoxes[] = {
    {-.18f,0,-.06f, -.06f,.75f,.06f, 220,220,205}, {.06f,0,-.06f, .18f,.75f,.06f, 220,220,205},
    {-.05f,.75f,-.05f, .05f,1.35f,.05f, 190,190,175}, {-.25f,.95f,-.1f, .25f,1.05f,.1f, 225,225,210},
    {-.27f,1.15f,-.11f, .27f,1.32f,.11f, 225,225,210}, {-.38f,.65f,-.06f, -.28f,1.32f,.06f, 210,210,195},
    {.28f,.65f,-.06f, .38f,1.32f,.06f, 210,210,195}, {-.23f,1.35f,-.23f, .23f,1.8f,.23f, 235,235,220},
    {-.16f,1.55f,.23f, -.04f,1.66f,.25f, 25,20,25}, {.04f,1.55f,.23f, .16f,1.66f,.25f, 25,20,25},
    {-.12f,1.41f,.23f, .12f,1.45f,.25f, 60,55,55}};
static const MobBox pigBoxes[] = {
    {-.3f,.25f,-.5f, .3f,.75f,.25f, 240,160,165}, {-.25f,.4f,.25f, .25f,.9f,.65f, 245,170,175},
    {-.12f,.48f,.65f, .12f,.65f,.73f, 215,115,130}, {-.18f,.7f,.65f, -.08f,.78f,.67f, 35,25,30}, {.08f,.7f,.65f, .18f,.78f,.67f, 35,25,30},
    {-.28f,0,-.45f, -.12f,.25f,-.29f, 215,130,140}, {.12f,0,-.45f, .28f,.25f,-.29f, 215,130,140},
    {-.28f,0,.05f, -.12f,.25f,.21f, 215,130,140}, {.12f,0,.05f, .28f,.25f,.21f, 215,130,140},
    {-.04f,.55f,-.58f, .04f,.63f,-.5f, 215,115,130}};
static const MobBox sheepBoxes[] = { // fluffy body, peach face. wool shades keep r - g == 3 so dyes find them
    // wool: body, back, sides, rump, chest, tail
    {-.36f,.42f,-.52f, .36f,1.0f,.26f, 240,237,227}, {-.29f,1.0f,-.45f, .29f,1.11f,.17f, 245,242,232},
    {-.42f,.52f,-.42f, -.36f,.9f,.16f, 232,229,219}, {.36f,.52f,-.42f, .42f,.9f,.16f, 232,229,219},
    {-.28f,.5f,-.6f, .28f,.93f,-.52f, 235,232,222}, {-.25f,.48f,.26f, .25f,.84f,.34f, 245,242,232},
    {-.1f,.72f,-.69f, .1f,.92f,-.6f, 245,242,232},
    // head, wool cap and fringe
    {-.21f,.72f,.3f, .21f,1.12f,.6f, 232,196,170}, {-.24f,1.05f,.28f, .24f,1.23f,.55f, 245,242,232},
    {-.13f,1.02f,.55f, .13f,1.13f,.63f, 240,237,227},
    // ears
    {-.35f,.93f,.36f, -.21f,1.02f,.48f, 214,172,148}, {.21f,.93f,.36f, .35f,1.02f,.48f, 214,172,148},
    // eyes with a sparkle, muzzle, nose, rosy cheeks
    {-.15f,.9f,.6f, -.07f,.99f,.612f, 25,20,25}, {.07f,.9f,.6f, .15f,.99f,.612f, 25,20,25},
    {-.105f,.955f,.612f, -.075f,.985f,.618f, 255,255,255}, {.115f,.955f,.612f, .145f,.985f,.618f, 255,255,255},
    {-.11f,.74f,.6f, .11f,.87f,.655f, 246,220,202}, {-.045f,.82f,.655f, .045f,.862f,.668f, 205,110,120},
    {-.2f,.83f,.6f, -.13f,.875f,.61f, 240,150,155}, {.13f,.83f,.6f, .2f,.875f,.61f, 240,150,155},
    // legs and hooves
    {-.25f,.09f,-.43f, -.12f,.42f,-.3f, 214,172,148}, {.12f,.09f,-.43f, .25f,.42f,-.3f, 214,172,148},
    {-.25f,.09f,.06f, -.12f,.42f,.19f, 214,172,148}, {.12f,.09f,.06f, .25f,.42f,.19f, 214,172,148},
    {-.26f,0,-.44f, -.11f,.09f,-.29f, 90,70,64}, {.11f,0,-.44f, .26f,.09f,-.29f, 90,70,64},
    {-.26f,0,.05f, -.11f,.09f,.2f, 90,70,64}, {.11f,0,.05f, .26f,.09f,.2f, 90,70,64}};
static const MobBox cowBoxes[] = {
    {-.36f,.5f,-.65f, .36f,1.15f,.35f, 130,82,55}, {-.37f,.75f,-.45f, .37f,1.16f,-.1f, 240,235,225},
    {-.26f,.85f,.35f, .26f,1.35f,.75f, 130,82,55}, {-.2f,.85f,.75f, .2f,1.03f,.82f, 235,175,165},
    {-.34f,1.27f,.45f, -.26f,1.45f,.55f, 235,225,190}, {.26f,1.27f,.45f, .34f,1.45f,.55f, 235,225,190},
    {-.19f,1.13f,.75f, -.09f,1.22f,.77f, 25,20,25}, {.09f,1.13f,.75f, .19f,1.22f,.77f, 25,20,25},
    {-.32f,0,-.58f, -.14f,.5f,-.4f, 95,60,42}, {.14f,0,-.58f, .32f,.5f,-.4f, 95,60,42},
    {-.32f,0,.1f, -.14f,.5f,.28f, 95,60,42}, {.14f,0,.1f, .32f,.5f,.28f, 95,60,42}};
static const MobBox chickenBoxes[] = {
    {-.22f,.2f,-.28f, .22f,.55f,.18f, 248,248,245}, {-.28f,.3f,-.2f, -.22f,.48f,.08f, 225,225,220},
    {.22f,.3f,-.2f, .28f,.48f,.08f, 225,225,220}, {-.15f,.45f,.1f, .15f,.82f,.34f, 250,250,247},
    {-.08f,.58f,.34f, .08f,.67f,.46f, 245,170,35}, {-.04f,.49f,.34f, .04f,.58f,.38f, 215,45,45},
    {-.05f,.82f,.14f, .05f,.9f,.28f, 215,45,45},
    {-.12f,.7f,.34f, -.06f,.76f,.36f, 25,20,25}, {.06f,.7f,.34f, .12f,.76f,.36f, 25,20,25},
    {-.14f,0,-.04f, -.06f,.2f,.04f, 240,150,30}, {.06f,0,-.04f, .14f,.2f,.04f, 240,150,30}};
static const MobBox fishBoxes[] = {
    {-.09f,.06f,-.2f, .09f,.32f,.2f, 245,135,35}, {-.06f,.1f,.2f, .06f,.28f,.3f, 245,135,35},
    {-.095f,.06f,-.03f, .095f,.32f,.05f, 250,250,250}, {-.02f,.1f,-.3f, .02f,.28f,-.2f, 235,100,25},
    {-.02f,.04f,-.4f, .02f,.34f,-.3f, 235,100,25}, {-.02f,.32f,-.1f, .02f,.4f,.08f, 235,100,25},
    {-.1f,.22f,.12f, -.09f,.27f,.18f, 20,20,30}, {.09f,.22f,.12f, .1f,.27f,.18f, 20,20,30}};
static const MobBox blueFishBoxes[] = {
    {-.09f,.06f,-.2f, .09f,.32f,.2f, 60,140,230}, {-.06f,.1f,.2f, .06f,.28f,.3f, 60,140,230},
    {-.095f,.06f,-.03f, .095f,.32f,.05f, 250,250,250}, {-.02f,.1f,-.3f, .02f,.28f,-.2f, 245,205,50},
    {-.02f,.04f,-.4f, .02f,.34f,-.3f, 245,205,50}, {-.02f,.32f,-.1f, .02f,.4f,.08f, 245,205,50},
    {-.1f,.22f,.12f, -.09f,.27f,.18f, 20,20,30}, {.09f,.22f,.12f, .1f,.27f,.18f, 20,20,30}};
static const MobBox axolotlBoxes[] = {
    {-.14f,.06f,-.3f, .14f,.26f,.16f, 248,170,195}, {-.2f,.08f,.16f, .2f,.34f,.42f, 250,180,202},
    {-.03f,.08f,-.58f, .03f,.28f,-.3f, 235,130,165},
    {-.3f,.26f,.2f, -.2f,.32f,.28f, 215,60,120}, {.2f,.26f,.2f, .3f,.32f,.28f, 215,60,120},
    {-.29f,.16f,.2f, -.2f,.22f,.28f, 215,60,120}, {.2f,.16f,.2f, .29f,.22f,.28f, 215,60,120},
    {-.13f,.22f,.42f, -.07f,.28f,.44f, 30,20,35}, {.07f,.22f,.42f, .13f,.28f,.44f, 30,20,35},
    {-.24f,0,.02f, .24f,.08f,.1f, 235,140,170}, {-.24f,0,-.24f, .24f,.08f,-.16f, 235,140,170}};
static const MobBox zombieBoxes[] = { // ragged coat, messy hair, one eye bigger, uneven arms
    {-.22f,0,-.12f, -.02f,.7f,.12f, 92,74,58}, {.02f,.1f,-.12f, .22f,.7f,.12f, 92,74,58},
    {.04f,0,-.1f, .2f,.1f,.14f, 135,165,120}, {-.27f,.7f,-.15f, .27f,1.35f,.15f, 118,62,66},
    {-.07f,.7f,.15f, .07f,1.22f,.17f, 196,184,150}, {-.42f,1.12f,-.1f, -.27f,1.3f,.55f, 135,165,120},
    {.27f,.72f,-.08f, .42f,1.32f,.1f, 135,165,120}, {-.25f,1.35f,-.23f, .25f,1.78f,.23f, 145,176,128},
    {-.27f,1.72f,-.25f, .27f,1.88f,.18f, 55,45,48}, {-.17f,1.52f,.23f, -.04f,1.66f,.25f, 250,235,120},
    {.07f,1.55f,.23f, .15f,1.63f,.25f, 30,25,30}, {-.12f,1.4f,.23f, .1f,1.45f,.25f, 60,45,45}};
#include "newmobs.h"
static const MobBox creeperBoxes[] = { // four short feet, a tall body and that face
    {-.24f,0,.04f, -.02f,.42f,.30f, 62,140,58, 1}, {.02f,0,.04f, .24f,.42f,.30f, 80,168,70, 2},
    {-.24f,0,-.30f, -.02f,.42f,-.04f, 80,168,70, 2}, {.02f,0,-.30f, .24f,.42f,-.04f, 62,140,58, 1},
    {-.23f,.42f,-.13f, .23f,1.2f,.13f, 92,178,76}, {-.27f,1.2f,-.27f, .27f,1.72f,.27f, 104,192,84},
    {-.18f,1.48f,.27f, -.06f,1.60f,.285f, 18,26,18}, {.06f,1.48f,.27f, .18f,1.60f,.285f, 18,26,18},
    {-.06f,1.36f,.27f, .06f,1.48f,.285f, 18,26,18}, {-.12f,1.26f,.27f, .12f,1.40f,.285f, 18,26,18}};
static const MobBox golemBoxes[] = { // Minecraft shape: wide chest, thin waist, long arms, head pushed forward
    // legs and feet
    {-.37f,.16f,-.17f, -.08f,1.0f,.17f, 184,178,168, 1}, {.08f,.16f,-.17f, .37f,1.0f,.17f, 184,178,168, 2},
    {-.39f,0,-.19f, -.07f,.16f,.22f, 146,138,128, 1}, {.07f,0,-.19f, .39f,.16f,.22f, 146,138,128, 2},
    // waist and chest
    {-.28f,.95f,-.19f, .28f,1.22f,.19f, 150,142,132}, {-.6f,1.22f,-.31f, .6f,2.1f,.31f, 214,208,197},
    // arms down to the knees, with darker fists
    {-.92f,.7f,-.17f, -.61f,2.08f,.17f, 198,192,181, 3}, {.61f,.7f,-.17f, .92f,2.08f,.17f, 198,192,181, 4},
    {-.93f,.4f,-.18f, -.6f,.7f,.18f, 164,156,145, 3}, {.6f,.4f,-.18f, .93f,.7f,.18f, 164,156,145, 4},
    // head, heavy brow, red eyes, long nose
    {-.25f,2.06f,.06f, .25f,2.66f,.5f, 218,212,201, 5}, {-.23f,2.43f,.5f, .23f,2.5f,.535f, 128,118,106, 5},
    {-.18f,2.35f,.5f, -.08f,2.42f,.515f, 255,120,40, 5}, {.08f,2.35f,.5f, .18f,2.42f,.515f, 255,120,40, 5},
    {-.07f,2.05f,.5f, .07f,2.36f,.64f, 190,164,140, 5},
    // chest lines and cracks
    {-.6f,1.22f,.31f, .6f,1.34f,.322f, 170,162,150}, {-.015f,1.34f,.31f, .015f,1.86f,.32f, 160,152,141},
    {.34f,1.5f,.31f, .37f,1.74f,.32f, 130,120,108}, {.37f,1.71f,.31f, .47f,1.74f,.32f, 130,120,108},
    // vines and leaves: front, back, one arm and one leg
    {-.48f,1.34f,.31f, -.42f,2.1f,.33f, 76,122,48}, {-.42f,1.58f,.31f, -.24f,1.64f,.33f, 76,122,48},
    {-.3f,1.48f,.31f, -.2f,1.58f,.335f, 100,150,58}, {-.55f,1.82f,.31f, -.48f,1.92f,.335f, 100,150,58},
    {.18f,1.4f,-.33f, .25f,2.1f,-.31f, 76,122,48}, {.74f,1.45f,.17f, .8f,2.08f,.19f, 76,122,48, 4},
    {.65f,1.62f,.17f, .74f,1.72f,.195f, 100,150,58, 4}, {-.26f,.45f,.17f, -.2f,.98f,.19f, 76,122,48, 1},
    // shoulder plates, belt, knee and wrist bands
    {-.95f,1.94f,-.22f, -.59f,2.16f,.22f, 128,132,136, 3}, {.59f,1.94f,-.22f, .95f,2.16f,.22f, 128,132,136, 4},
    {-.3f,1.06f,-.205f, .3f,1.17f,.205f, 176,130,66},
    {-.385f,.52f,-.185f, -.065f,.62f,.185f, 128,132,136, 1}, {.065f,.52f,-.185f, .385f,.62f,.185f, 128,132,136, 2},
    {-.945f,.7f,-.195f, -.585f,.8f,.195f, 176,130,66, 3}, {.585f,.7f,-.195f, .945f,.8f,.195f, 176,130,66, 4},
    // glowing heart on the chest, and a poppy held in one hand
    {-.13f,1.62f,.32f, .13f,1.86f,.335f, 128,132,136}, {-.07f,1.68f,.335f, .07f,1.8f,.345f, 255,170,50},
    {-.775f,.42f,.18f, -.745f,.74f,.21f, 76,122,48, 3}, {-.83f,.72f,.15f, -.69f,.84f,.25f, 214,52,48, 3}};
static const MobBox foxBoxes[] = { // orange, white cheeks and tail tip, dark legs
    {-.17f,.2f,-.36f, .17f,.46f,.18f, 225,120,40}, {-.21f,.3f,.18f, .21f,.6f,.45f, 232,130,45},
    {-.21f,.3f,.45f, -.07f,.41f,.47f, 245,240,230}, {.07f,.3f,.45f, .21f,.41f,.47f, 245,240,230},
    {-.08f,.3f,.45f, .08f,.42f,.62f, 245,240,230}, {-.035f,.39f,.62f, .035f,.44f,.64f, 35,25,25},
    {-.15f,.46f,.45f, -.07f,.52f,.465f, 35,25,25}, {.07f,.46f,.45f, .15f,.52f,.465f, 35,25,25},
    {-.21f,.6f,.22f, -.09f,.75f,.3f, 90,50,30}, {.09f,.6f,.22f, .21f,.75f,.3f, 90,50,30},
    {-.16f,0,-.34f, -.07f,.2f,-.25f, 60,40,32}, {.07f,0,-.34f, .16f,.2f,-.25f, 60,40,32},
    {-.16f,0,.07f, -.07f,.2f,.16f, 60,40,32}, {.07f,0,.07f, .16f,.2f,.16f, 60,40,32},
    {-.12f,.24f,-.68f, .12f,.46f,-.36f, 225,120,40}, {-.09f,.27f,-.82f, .09f,.43f,-.68f, 245,240,230}};
static const MobBox beeBoxes[] = {
    {-0.2f,0.1f,-0.24f,0.2f,0.46f,0.22f, 240,195,40},
    {-0.205f,0.095f,-0.14f,0.205f,0.465f,-0.04f, 30,28,32},
    {-0.205f,0.095f,0.04f,0.205f,0.465f,0.11f, 30,28,32},
    {-0.44f,0.46f,-0.1f,-0.06f,0.49f,0.14f, 225,230,240},
    {0.06f,0.46f,-0.1f,0.44f,0.49f,0.14f, 225,230,240},
    {-0.02f,0.24f,-0.32f,0.02f,0.28f,-0.24f, 30,28,32},
    {-0.12f,0.46f,0.18f,-0.09f,0.6f,0.21f, 30,28,32},
    {0.09f,0.46f,0.18f,0.12f,0.6f,0.21f, 30,28,32},
    {-0.15f,0.28f,0.22f,-0.07999999999999999f,0.35000000000000003f,0.235f, 30,28,32},
    {0.07999999999999999f,0.28f,0.22f,0.15f,0.35000000000000003f,0.235f, 30,28,32}};
static const MobBox pandaBoxes[] = {
    {-0.42f,0.3f,-0.6f,0.42f,1.0f,0.28f, 240,240,235},
    {-0.43f,0.32f,0.02f,0.43f,1.01f,0.26f, 30,28,32},
    {-0.33f,0.5f,0.28f,0.33f,1.1f,0.72f, 240,240,235},
    {-0.36f,1.04f,0.34f,-0.18f,1.22f,0.46f, 30,28,32},
    {0.18f,1.04f,0.34f,0.36f,1.22f,0.46f, 30,28,32},
    {-0.24f,0.74f,0.72f,-0.08f,0.9f,0.735f, 30,28,32},
    {0.08f,0.74f,0.72f,0.24f,0.9f,0.735f, 30,28,32},
    {-0.19f,0.8f,0.735f,-0.12f,0.86f,0.745f, 240,240,235},
    {0.12f,0.8f,0.735f,0.19f,0.86f,0.745f, 240,240,235},
    {-0.07f,0.62f,0.72f,0.07f,0.71f,0.75f, 30,28,32},
    {-0.4f,0.0f,-0.55f,-0.16f,0.32f,-0.31f, 30,28,32},
    {-0.4f,0.0f,0.0f,-0.16f,0.32f,0.24f, 30,28,32},
    {0.16f,0.0f,-0.55f,0.4f,0.32f,-0.31f, 30,28,32},
    {0.16f,0.0f,0.0f,0.4f,0.32f,0.24f, 30,28,32}};
static const MobBox dolphinBoxes[] = {
    {-0.2f,0.1f,-0.45f,0.2f,0.5f,0.35f, 130,150,170},
    {-0.18f,0.08f,-0.4f,0.18f,0.18f,0.38f, 215,225,232},
    {-0.17f,0.14f,0.35f,0.17f,0.46f,0.6f, 130,150,170},
    {-0.06f,0.16f,0.6f,0.06f,0.26f,0.85f, 150,170,188},
    {-0.03f,0.5f,-0.18f,0.03f,0.74f,0.08f, 105,125,148},
    {-0.42f,0.14f,0.0f,-0.2f,0.19f,0.2f, 105,125,148},
    {0.2f,0.14f,0.0f,0.42f,0.19f,0.2f, 105,125,148},
    {-0.09f,0.2f,-0.72f,0.09f,0.4f,-0.45f, 130,150,170},
    {-0.3f,0.24f,-0.92f,0.3f,0.3f,-0.72f, 105,125,148},
    {-0.175f,0.3f,0.44f,-0.165f,0.37f,0.51f, 30,28,32},
    {0.165f,0.3f,0.44f,0.175f,0.37f,0.51f, 30,28,32}};
static const MobBox llamaBoxes[] = {
    {-0.3f,0.65f,-0.6f,0.3f,1.15f,0.3f, 200,170,130},
    {-0.17f,1.0f,0.2f,0.17f,1.72f,0.48f, 200,170,130},
    {-0.2f,1.5f,0.2f,0.2f,1.86f,0.6f, 200,170,130},
    {-0.12f,1.5f,0.6f,0.12f,1.68f,0.76f, 235,220,195},
    {-0.18f,1.86f,0.24f,-0.08f,2.05f,0.32f, 200,170,130},
    {0.08f,1.86f,0.24f,0.18f,2.05f,0.32f, 200,170,130},
    {-0.31f,0.9f,-0.4f,0.31f,1.17f,0.05f, 170,60,55},
    {-0.06f,0.85f,-0.68f,0.06f,1.05f,-0.6f, 200,170,130},
    {-0.17f,1.72f,0.6f,-0.1f,1.79f,0.615f, 30,28,32},
    {0.1f,1.72f,0.6f,0.17f,1.79f,0.615f, 30,28,32},
    {-0.28f,0.0f,-0.55f,-0.12f,0.65f,-0.39f, 175,145,110},
    {-0.28f,0.0f,0.08f,-0.12f,0.65f,0.24f, 175,145,110},
    {0.12f,0.0f,-0.55f,0.28f,0.65f,-0.39f, 175,145,110},
    {0.12f,0.0f,0.08f,0.28f,0.65f,0.24f, 175,145,110}};
static const MobBox goatBoxes[] = {
    {-0.28f,0.5f,-0.5f,0.28f,1.0f,0.28f, 225,220,208},
    {-0.18f,0.85f,0.25f,0.18f,1.25f,0.62f, 235,230,220},
    {-0.13f,0.85f,0.62f,0.13f,1.02f,0.72f, 190,180,165},
    {-0.16f,1.25f,0.3f,-0.08f,1.55f,0.38f, 120,100,75},
    {0.08f,1.25f,0.3f,0.16f,1.55f,0.38f, 120,100,75},
    {-0.3f,1.08f,0.3f,-0.18f,1.16f,0.42f, 225,220,208},
    {0.18f,1.08f,0.3f,0.3f,1.16f,0.42f, 225,220,208},
    {-0.05f,0.7f,0.56f,0.05f,0.85f,0.64f, 205,198,185},
    {-0.05f,0.85f,-0.6f,0.05f,1.05f,-0.5f, 225,220,208},
    {-0.15f,1.1f,0.62f,-0.07999999999999999f,1.1700000000000002f,0.635f, 30,28,32},
    {0.07999999999999999f,1.1f,0.62f,0.15f,1.1700000000000002f,0.635f, 30,28,32},
    {-0.26f,0.0f,-0.46f,-0.12f,0.5f,-0.32f, 150,140,128},
    {-0.26f,0.0f,0.08f,-0.12f,0.5f,0.22f, 150,140,128},
    {0.12f,0.0f,-0.46f,0.26f,0.5f,-0.32f, 150,140,128},
    {0.12f,0.0f,0.08f,0.26f,0.5f,0.22f, 150,140,128}};
static const MobBox striderBoxes[] = {
    {-0.30f,0.00f,-0.12f,-0.12f,0.60f,0.10f, 120,40,48},
    {0.12f,0.00f,-0.12f,0.30f,0.60f,0.10f, 120,40,48},
    {-0.42f,0.60f,-0.40f,0.42f,1.40f,0.40f, 165,55,60},
    {-0.24f,1.05f,0.40f,-0.10f,1.17f,0.42f, 230,225,215},
    {0.10f,1.05f,0.40f,0.24f,1.17f,0.42f, 230,225,215},
    {-0.19f,1.05f,0.42f,-0.12f,1.14f,0.43f, 35,22,26},
    {0.12f,1.05f,0.42f,0.19f,1.14f,0.43f, 35,22,26},
    {-0.20f,0.82f,0.40f,0.20f,0.87f,0.42f, 35,22,26},
    {-0.58f,1.15f,-0.05f,-0.42f,1.20f,0.05f, 120,40,48},
    {0.42f,1.15f,-0.05f,0.58f,1.20f,0.05f, 120,40,48},
    {-0.55f,0.90f,-0.25f,-0.42f,0.95f,-0.15f, 120,40,48},
    {0.42f,0.90f,-0.25f,0.55f,0.95f,-0.15f, 120,40,48},
    {-0.20f,1.40f,-0.10f,-0.16f,1.50f,-0.06f, 35,22,26},
    {0.10f,1.40f,0.10f,0.14f,1.50f,0.14f, 35,22,26},
    {0.00f,1.40f,-0.25f,0.04f,1.48f,-0.21f, 35,22,26}};
static const MobBox allayBoxes[] = {
    {-0.17f,0.38f,-0.14f,0.17f,0.70f,0.18f, 90,200,240},
    {-0.12f,0.50f,0.18f,-0.06f,0.60f,0.19f, 30,40,70},
    {0.06f,0.50f,0.18f,0.12f,0.60f,0.19f, 30,40,70},
    {-0.11f,0.14f,-0.08f,0.11f,0.38f,0.10f, 90,200,240},
    {-0.18f,0.18f,-0.03f,-0.11f,0.36f,0.05f, 90,200,240},
    {0.11f,0.18f,-0.03f,0.18f,0.36f,0.05f, 90,200,240},
    {-0.40f,0.28f,-0.24f,-0.12f,0.54f,-0.20f, 190,235,255},
    {0.12f,0.28f,-0.24f,0.40f,0.54f,-0.20f, 190,235,255}};
static const MobBox snifferBoxes[] = {
    {-0.45f,0.40f,-0.70f,0.45f,1.10f,0.30f, 160,55,45},
    {-0.47f,1.10f,-0.72f,0.47f,1.25f,0.32f, 80,140,60},
    {-0.32f,0.50f,0.30f,0.32f,1.15f,0.70f, 160,55,45},
    {-0.34f,0.45f,0.70f,0.34f,0.78f,0.98f, 235,200,90},
    {-0.24f,0.90f,0.70f,-0.14f,1.00f,0.71f, 40,30,28},
    {0.14f,0.90f,0.70f,0.24f,1.00f,0.71f, 40,30,28},
    {-0.18f,0.66f,0.98f,-0.08f,0.73f,0.99f, 40,30,28},
    {0.08f,0.66f,0.98f,0.18f,0.73f,0.99f, 40,30,28},
    {-0.10f,1.25f,-0.35f,0.04f,1.45f,-0.21f, 225,120,160},
    {-0.43f,0.00f,-0.65f,-0.23f,0.40f,-0.45f, 90,70,55},
    {-0.43f,0.00f,0.05f,-0.23f,0.40f,0.25f, 90,70,55},
    {0.23f,0.00f,-0.65f,0.43f,0.40f,-0.45f, 90,70,55},
    {0.23f,0.00f,0.05f,0.43f,0.40f,0.25f, 90,70,55}};
static const MobBox mooshroomBoxes[] = {
    {-0.36f,0.50f,-0.65f,0.36f,1.15f,0.35f, 190,40,45},
    {-0.37f,0.75f,-0.45f,0.37f,1.16f,-0.10f, 240,235,230},
    {-0.26f,0.85f,0.35f,0.26f,1.35f,0.75f, 190,40,45},
    {-0.20f,0.85f,0.75f,0.20f,1.03f,0.82f, 220,190,185},
    {-0.34f,1.27f,0.45f,-0.26f,1.45f,0.55f, 235,225,190},
    {0.26f,1.27f,0.45f,0.34f,1.45f,0.55f, 235,225,190},
    {-0.19f,1.13f,0.75f,-0.09f,1.22f,0.77f, 40,30,28},
    {0.09f,1.13f,0.75f,0.19f,1.22f,0.77f, 40,30,28},
    {-0.23f,1.15f,-0.50f,-0.13f,1.29f,-0.40f, 240,235,230},
    {-0.33f,1.29f,-0.60f,-0.03f,1.41f,-0.30f, 190,40,45},
    {-0.23f,1.41f,-0.50f,-0.13f,1.42f,-0.40f, 240,235,230},
    {0.11f,1.15f,-0.15f,0.21f,1.29f,-0.05f, 240,235,230},
    {0.01f,1.29f,-0.25f,0.31f,1.41f,0.05f, 190,40,45},
    {0.11f,1.41f,-0.15f,0.21f,1.42f,-0.05f, 240,235,230},
    {-0.05f,1.35f,0.50f,0.05f,1.49f,0.60f, 240,235,230},
    {-0.15f,1.49f,0.40f,0.15f,1.61f,0.70f, 190,40,45},
    {-0.05f,1.61f,0.50f,0.05f,1.62f,0.60f, 240,235,230},
    {-0.32f,0.00f,-0.58f,-0.14f,0.50f,-0.40f, 120,35,38},
    {-0.32f,0.00f,0.10f,-0.14f,0.50f,0.28f, 120,35,38},
    {0.14f,0.00f,-0.58f,0.32f,0.50f,-0.40f, 120,35,38},
    {0.14f,0.00f,0.10f,0.32f,0.50f,0.28f, 120,35,38}};
struct Model { const MobBox *box; int n; };
#define MODEL(a) {a, (int)(sizeof(a) / sizeof(a[0]))}
static const Model models[KINDS] = {{nullptr, 0}, MODEL(zombieBoxes), MODEL(spiderBoxes), MODEL(skeletonBoxes), 
                                    MODEL(pigBoxes), MODEL(sheepBoxes), MODEL(cowBoxes), MODEL(chickenBoxes), MODEL(fishBoxes), MODEL(blueFishBoxes), MODEL(axolotlBoxes),
    MODEL(armadilloBoxes), MODEL(camelBoxes), MODEL(catBoxes), MODEL(wildcatBoxes), MODEL(donkeyBoxes), MODEL(horseBoxes), MODEL(muleBoxes), MODEL(bonehorseBoxes), MODEL(frogBoxes), MODEL(blossomcowBoxes), MODEL(parrotBoxes), MODEL(rabbitBoxes), MODEL(turtleBoxes), MODEL(snowmanBoxes), MODEL(mossbackBoxes), MODEL(hopperBoxes), MODEL(farmerBoxes), MODEL(peddlerBoxes), MODEL(batBoxes), MODEL(mothBoxes), MODEL(codBoxes), MODEL(salmonBoxes), MODEL(pufferBoxes), MODEL(tadpoleBoxes), MODEL(squidBoxes), MODEL(glowsquidBoxes), MODEL(creeperBoxes), MODEL(golemBoxes), MODEL(foxBoxes), MODEL(beeBoxes), MODEL(pandaBoxes), MODEL(dolphinBoxes), MODEL(llamaBoxes), MODEL(goatBoxes), MODEL(striderBoxes), MODEL(allayBoxes), MODEL(snifferBoxes), MODEL(mooshroomBoxes)};
const int MAXMOB = 22;
const int MAXBOX = 40;
// pixel clothes take more vertices, so only FANCY villagers get them at once. Extra ones wear plain colors
const int FANCY = 3, FANCYV = 6500;
const int MOBV = (MAXMOB - FANCY) * MAXBOX * 36 + FANCY * FANCYV + 4 * 36; // the last part is the bell
static float mobCamYaw = 0; // where you look
const float BELL_SECONDS = 40; // how long villagers stay in after the bell
static float bellTime = 0, bellAt[3];
static bool bellThere = false;
static int buildState = 0; // builders: 0 free, 1 following you, 2 walking to the spot, 3 building
static float mobEye[2];     // where you are (x, z): far villagers are drawn simpler
static_assert(FANCYV >= MAXBOX * 36, "a plain villager must also fit");
static_assert(sizeof(farmerBoxes) / sizeof(MobBox) <= MAXBOX && sizeof(peddlerBoxes) / sizeof(MobBox) <= MAXBOX, "raise MAXBOX");
static Mob mobs[MAXMOB];
static float shove[2];   // a goat's push on you this frame
struct Spit { float x, y, z, vx, vy, vz, life; };
static Spit spits[6];
// lava: the low empty places of the Nether. it is not a block, so saved worlds stay the same
const int LAVA_TOP = 8;
struct Pool { short used, x, y, z, nether; };
const int POOLS = 64;
static Pool pools[POOLS]; // lava you poured from a bucket
static Pool *poolAt(int x, int y, int z) {
    for (Pool &q : pools)
        if (q.used && q.x == x && q.y == y && q.z == z && q.nether == (short)inNether) return &q;
    return nullptr;
}
static bool isLava(float x, float y, float z) {
    if (!inEnd && x >= 0 && z >= 0 && x < W && z < D && y >= 1 && y < H && poolAt((int)x, (int)y, (int)z) && get((int)x, (int)y, (int)z) == AIR) return true;
    if (!inNether || x < 0 || z < 0 || x >= W || z >= D || y < 1 || y >= LAVA_TOP) return false;
    const int bx = (int)x, by = (int)y, bz = (int)z;
    if (get(bx, by, bz) != AIR) return false;
    for (int dx = -2; dx <= 2; dx++) // none right beside a portal, so arriving is safe
        for (int dz = -2; dz <= 2; dz++)
            for (int dy = -2; dy <= 2; dy++)
                if (get(bx + dx, by + dy, bz + dz) == PORTAL) return false;
    return true;
}
static bool rideable(int t) { return t == STRIDER || t == HORSE || t == DONKEY || t == MULE || t == BONEHORSE; }
static int rideMob = -1; // the strider you are sitting on, -1 = none
static float spawnWait = 5;
static bool boom;       // a creeper went off: world.h breaks the blocks
static float boomAt[3];

static void clearMobs() {
    memset(mobs, 0, sizeof(mobs));
    rideMob = -1;
    bellTime = 0, bellThere = false;
    buildState = 0;
    memset(spits, 0, sizeof(spits));
    spawnWait = 8;
}
static void spawnMob(int type, const float *p) {
    for (int i = 0; i < MAXMOB; i++) {
        if (mobs[i].alive) continue;
        float a = (rand() % 628) / 100.0f, far = 9 + rand() % 7;
        float x = p[0] + sinf(a) * far, z = p[2] + cosf(a) * far;
        if (x < 1 || z < 1 || x >= W - 1 || z >= D - 1) return;
        int y = inNether ? 16 : H - 1; // start below the Nether roof
        while (y > 0 && !get((int)x, y, (int)z)) y--;
        int under = get((int)x, y, (int)z);
        bool netherGround = under == NEWBLOCK + 6 || under == NEWBLOCK + 7;
        if (under != GRASS && under != DIRT && under != SAND && under != STONE && !netherGround) return; // not in water or on roofs
        if (blocked(x, y + 1.01f, z)) return;
        if (inNether && y + 1 < LAVA_TOP) { // that spot is under lava: only striders belong there
            if (type != STRIDER) return;
            y = LAVA_TOP - 1;
        }
        mobs[i] = {true, type, x, y + 1.01f, z, 0, (rand() % 628) / 100.0f, 1, 0, mobHp[type]};
        return;
    }
}
// puts a fish or axolotl into water near the player, if there is any
static void spawnSwimmer(const float *p) {
    for (int i = 0; i < MAXMOB; i++) {
        if (mobs[i].alive) continue;
        for (int tries = 0; tries < 40; tries++) {
            float a = (rand() % 628) / 100.0f, far = 4 + rand() % 14;
            float x = p[0] + sinf(a) * far, z = p[2] + cosf(a) * far;
            if (x < 1 || z < 1 || x >= W - 1 || z >= D - 1) continue;
            int y = H - 1;
            while (y > 0 && !get((int)x, y, (int)z)) y--;
            if (get((int)x, y, (int)z) != WATER) continue;
            int pickFish = rand() % 10; // the first three, then the six new ones
            int type = pickFish == 9 ? DOLPHIN : pickFish < 3 ? FISH + pickFish : COD + pickFish - 3;
            mobs[i] = {true, type, x, y + 0.3f, z, 0, (rand() % 628) / 100.0f, 0, 0, mobHp[type]};
            return;
        }
        return;
    }
}
static bool inWater(float x, float y, float z) { return isWet(get((int)floorf(x), (int)floorf(y), (int)floorf(z))); }
// a baby between two fed parents, if there is a free place
static bool haveBaby(Mob &a, Mob &b) {
    for (int i = 0; i < MAXMOB; i++) {
        if (mobs[i].alive) continue;
        mobs[i] = {true, a.type, (a.x + b.x) / 2, a.y + 0.05f, (a.z + b.z) / 2, 0, a.yaw, 1, 0, mobHp[a.type]};
        mobs[i].baby = 120;
        mobs[i].kept = true;
        a.love = b.love = 0;
        a.rest = b.rest = 60;
        return true;
    }
    return false;
}
// wheat for cows and sheep, carrots for pigs, seeds for chickens. null if it is not one of those
static const char *feedAnimal(Mob &m, int &wheat, int &carrots, int &seeds, bool creative) {
    int *food = m.type == COW || m.type == SHEEP || m.type == BLOSSOMCOW || m.type == MOOSHROOM ? &wheat : m.type == PIG ? &carrots : m.type == CHICKEN ? &seeds : nullptr;
    if (!food) return nullptr;
    if (m.baby > 0) return "Too young to have babies";
    if (m.rest > 0) return "It needs to rest first";
    if (m.love > 0) return "Feed another one too";
    int kept = 0;
    for (const Mob &o : mobs) kept += o.alive && o.kept;
    if (kept >= 8) return "Too many animals already";
    if (!creative && *food < 1) return food == &wheat ? "You need wheat" : food == &carrots ? "You need a carrot" : "You need wheat seeds";
    if (!creative) (*food)--;
    m.love = 30;
    m.kept = true;
    return "Love! Feed another one";
}
// moves every mob and returns how much damage the player takes. diff: 0 no monsters, 1 easy, 2 normal, 3 hard
// attacker is set to the kind of mob that hit you
static int updateMobs(float dt, const float *p, int diff, bool night, int &attacker) {
    int slimes = 0, monsters = 0, animals = 0, swimmers = 0, damage = 0;
    for (int i = 0; i < MAXMOB; i++) {
        if (!mobs[i].alive) continue;
        if (mobs[i].type == SLIME) slimes++;
        else if (hostile(mobs[i].type)) monsters++;
        else if (swims(mobs[i].type)) swimmers++;
        else animals++;
    }
    shove[0] = shove[1] = 0;
    for (Spit &s : spits) { // llama spit
        if (s.life <= 0) continue;
        s.life -= dt;
        s.x += s.vx * dt, s.y += s.vy * dt, s.z += s.vz * dt;
        if (blocked(s.x, s.y, s.z)) s.life = 0;
        else if (fabsf(s.x - p[0]) < 0.4f && fabsf(s.z - p[2]) < 0.4f && s.y > p[1] && s.y < p[1] + 1.8f) {
            s.life = 0;
            if (diff) damage += 1, attacker = LLAMA;
        }
    }
    if ((spawnWait -= dt) <= 0) {
        spawnWait = 6 - diff;
        if (inNether) { // monsters and striders live here
            if (animals < 3) spawnMob(STRIDER, p); // friendly, so they come even on Peaceful
            if (diff && monsters < diff + 3) spawnMob(rand() % 2 ? ZOMBIE : SPIDER + rand() % 2, p);
        } else {
        if (swimmers < 5) spawnSwimmer(p);
        if (diff && night && monsters < diff + 3) spawnMob(rand() % 4 == 0 ? CREEPER : rand() % 2 ? ZOMBIE : SPIDER + rand() % 2, p);
        else if (!night && animals < 8) {
            // only animals that spawn by themselves in Minecraft, mostly farm animals
            static const int farm[4] = {PIG, SHEEP, COW, CHICKEN};
            static const int wild[18] = {ALLAY, SNIFFER, MOOSHROOM, BEE, PANDA, LLAMA, GOAT, FOX, RABBIT, HORSE, DONKEY, FROG, TURTLE, PARROT, CAT, WILDCAT, ARMADILLO, CAMEL};
            spawnMob(rand() % 4 ? farm[rand() % 4] : wild[rand() % 18], p);
        }
        else if (diff && slimes < 2) spawnMob(SLIME, p);
        if (night && rand() % 8 == 0 && animals < 8) spawnMob(BAT, p);
        }
    }
    for (int i = 0; i < MAXMOB; i++) {
        Mob &m = mobs[i];
        if (!m.alive) continue;
        bool bad = hostile(m.type);
        if (bad && (!diff || (m.type != SLIME && !night))) { m.alive = false; continue; } // monsters leave by morning
        if (m.cool > 0) m.cool -= dt;
        if (m.hurt > 0) m.hurt -= dt;
        float dx = p[0] - m.x, dz = p[2] - m.z, dist = sqrtf(dx * dx + dz * dz);
        if (dist > 26 && !m.kept) { m.alive = false; continue; }
        if (m.baby > 0) m.baby -= dt;
        if (m.rest > 0) m.rest -= dt;
        if (bad && dist < 12) m.yaw = atan2f(dx, dz);
        else if (rand() % 120 == 0) m.yaw = (rand() % 628) / 100.0f; // wander
        int foe = -1; // the monster an iron golem is after. its peek is the arm swing timer
        if (m.type == IRONGOLEM) {
            if (m.peek > 0) m.peek -= dt;
            float nearest = 100; // 10 blocks, squared
            for (int j = 0; j < MAXMOB; j++) {
                const Mob &o = mobs[j];
                if (!o.alive || !hostile(o.type) || o.type == CREEPER) continue; // golems leave creepers alone
                const float ox = o.x - m.x, oz = o.z - m.z, away = ox * ox + oz * oz;
                if (away < nearest && fabsf(o.y - m.y) < 2.5f) { nearest = away; foe = j; }
            }
            if (foe >= 0) {
                Mob &o = mobs[foe];
                m.yaw = atan2f(o.x - m.x, o.z - m.z);
                if (nearest < 2.6f && m.cool <= 0) { // swing: hurts and throws it up
                    o.hp -= 8;
                    o.hurt = 0.25f;
                    o.vy = 8;
                    m.cool = 1.2f;
                    m.peek = 0.4f;
                    playSfx(SFX_BREAK);
                    if (o.hp <= 0) o.alive = false;
                }
            }
        }
        if (m.love > 0) { // fed: look for another fed one of the same kind
            m.love -= dt;
            for (int j = 0; j < MAXMOB; j++) {
                Mob &o = mobs[j];
                if (j == i || !o.alive || o.type != m.type || o.love <= 0) continue;
                const float ox = o.x - m.x, oz = o.z - m.z;
                m.yaw = atan2f(ox, oz);
                if (ox * ox + oz * oz < 2.0f && haveBaby(m, o)) break;
            }
        }
        if (m.spit > 0) m.spit -= dt;
        if (m.carry > 0) m.carry -= dt, m.yaw = atan2f(dx, dz); // an allay bringing you something
        if (m.type == BEE || m.type == LLAMA || m.type == GOAT) {
            if (m.hurt > 0) m.anger = m.type == GOAT ? 4 : 6; // you hit it
            if (m.type == GOAT && diff && m.anger <= 0 && m.rest <= 0 && dist < 6 && rand() % 500 == 0) m.anger = 3;
        }
        if (m.anger > 0) {
            m.anger -= dt;
            if (diff && dist < 10) {
                m.yaw = atan2f(dx, dz);
                if (m.type == BEE) {
                    m.y += (p[1] + 1.0f - m.y) * dt;
                    if (dist < 0.8f && fabsf(p[1] + 1.0f - m.y) < 1) damage += 1, attacker = BEE, m.anger = 0; // one sting
                } else if (m.type == GOAT && dist < 1.1f && fabsf(p[1] - m.y) < 1.2f) {
                    damage += 1, attacker = GOAT, m.anger = 0, m.rest = 12;
                    if (dist > 0.1f) shove[0] += dx / dist * 1.2f, shove[1] += dz / dist * 1.2f;
                } else if (m.type == LLAMA && m.spit <= 0 && dist > 0.5f) {
                    for (Spit &s : spits) {
                        if (s.life > 0) continue;
                        const float t = dist / 7;
                        s = {m.x, m.y + 1.7f, m.z, dx / t, (p[1] + 1.2f - m.y - 1.7f) / t, dz / t, t + 0.3f};
                        m.spit = 2;
                        break;
                    }
                }
            }
        }
        if (swims(m.type)) { // swim around, turning back at the shore
            if (!inWater(m.x, m.y, m.z)) { m.alive = false; continue; } // its water is gone
            float swim = (m.hurt > 0 ? 2.5f : m.type == AXOLOTL ? 0.5f : m.type == DOLPHIN ? 2.2f : 1.0f) * dt;
            float sx = m.x + sinf(m.yaw) * swim, sz = m.z + cosf(m.yaw) * swim;
            if (inWater(sx + sinf(m.yaw) * 0.4f, m.y, sz + cosf(m.yaw) * 0.4f)) { m.x = sx; m.z = sz; }
            else m.yaw = (rand() % 628) / 100.0f;
            continue;
        }
        if (flies(m.type)) { // flutter about a block above the ground
            float fly = (m.carry > 0 ? 3.5f : m.anger > 0 ? 2.5f : m.hurt > 0 ? 2.5f : 1.0f) * dt;
            float fx = m.x + sinf(m.yaw) * fly, fz = m.z + cosf(m.yaw) * fly;
            if (!blocked(fx, m.y, fz)) { m.x = fx; m.z = fz; }
            else m.yaw = (rand() % 628) / 100.0f;
            float fy = m.y + (blocked(m.x, m.y - 1.2f, m.z) ? 0.8f : -0.8f) * dt;
            if (m.anger <= 0 && fy < H - 2 && !blocked(m.x, fy, m.z)) m.y = fy; // an angry bee steers itself
            continue;
        }
        bool ground = blocked(m.x, m.y - 0.1f, m.z);
        float speed = 0.6f; // animals stroll
        if (m.type == SLIME) speed = ground ? 0 : 1.8f; // slimes only move mid-hop
        else if (m.type == ZOMBIE) speed = 1.3f + diff * 0.2f;
        else if (m.type == SPIDER) speed = 1.9f + diff * 0.2f;
        else if (m.type == SKELETON) speed = 1.2f + diff * 0.2f;
        else if (m.type == CREEPER) speed = 1.3f + diff * 0.2f;
        else if (m.hurt > 0) speed = 2.5f; // a hit animal hurries off
        else if (bellTime > 0 && (m.type == FARMER || m.type == PEDDLER)) speed = 1.6f; // the bell: hurry home
        else if (m.love > 0) speed = 1.0f;
        if (m.type == CREEPER) { // close to you it stops, flashes, then blows up
            const bool close = fabsf(p[1] - m.y) < 2 && dist < (m.fuse > 0 ? 3.5f : 2.0f);
            m.fuse = close ? m.fuse + dt : m.fuse > dt ? m.fuse - dt : 0;
            if (close) speed = 0;
            if (m.fuse >= 1.5f) {
                m.alive = false;
                boom = true;
                boomAt[0] = m.x, boomAt[1] = m.y + 0.5f, boomAt[2] = m.z;
                const float far = sqrtf(dist * dist + (p[1] - m.y) * (p[1] - m.y));
                if (far < 4.5f) damage += (int)((4.5f - far) * (diff + 1)), attacker = CREEPER;
                continue;
            }
        }
        if (m.type == ZOMBIE || m.type == SKELETON) { // a missing leg slows it down
            if (m.lost & 1u) speed *= 0.6f;
            if (m.lost & 2u) speed *= 0.6f;
        }
        if (bad && dist < 0.8f) speed = 0;
        if (m.type == IRONGOLEM) speed = foe < 0 ? 0.9f : mobs[foe].alive && hypotf(mobs[foe].x - m.x, mobs[foe].z - m.z) > 1.3f ? 1.8f : 0;
        if ((m.type == FARMER || m.type == PEDDLER) && m.rest > 0) speed = 0; // asleep at home
        if (m.type == SLIME && ground && m.vy <= 0 && rand() % 40 == 0) m.vy = 6;
        if (m.type == PANDA && m.hurt <= 0) speed = 0.3f; // pandas are slow
        if (m.type == SNIFFER && m.hurt <= 0) speed = 0.35f;
        if (m.type == GOAT && ground && m.vy <= 0 && rand() % 150 == 0) m.vy = 10; // goats leap high
        if (m.anger > 0 && diff) speed = m.type == GOAT ? 3.5f : m.type == LLAMA ? 0 : speed;
        if (m.type == STRIDER && m.y <= LAVA_TOP && isLava(m.x, m.y - 0.1f, m.z)) { // walks on lava
            m.y = LAVA_TOP;
            m.vy = 0;
        }
        float nx = m.x + sinf(m.yaw) * speed * dt, nz = m.z + cosf(m.yaw) * speed * dt;
        if (m.type == FARMER || m.type == PEDDLER) { // heads turn, like in Minecraft
            if (dist < 6) { // watch the player, as far as a neck can turn
                float turn = remainderf(atan2f(dx, dz) - m.yaw, 6.2832f);
                m.lookYaw = turn < -1.3f ? -1.3f : turn > 1.3f ? 1.3f : turn;
                float tilt = -atan2f(p[1] - m.y, dist); // eyes are about as high as yours
                m.lookTilt = tilt < -0.6f ? -0.6f : tilt > 0.6f ? 0.6f : tilt;
                if (fabsf(turn) > 2.0f) m.lookYaw = m.lookTilt = 0; // you're behind them
            } else if (rand() % 90 == 0) { // now and then look at something else
                m.lookYaw = (rand() % 200 - 100) / 100.0f;
                m.lookTilt = (rand() % 50 - 20) / 100.0f;
            }
            // every few seconds they look down at the ground for a moment, even when you're near
            if (m.peek > 0) { m.peek -= dt; m.lookTilt = 0.65f; }
            else if (rand() % 200 == 0) m.peek = 1.2f;
            else if (dist >= 6 && m.lookTilt > 0.5f) m.lookTilt = 0; // look back up
            float ease = dt * 6 > 1 ? 1 : dt * 6;
            m.headYaw += (m.lookYaw - m.headYaw) * ease;
            m.headTilt += (m.lookTilt - m.headTilt) * ease;
        }
        const bool wet = inWater(m.x, m.y + 0.1f, m.z);
        // land animals turn away from water instead of walking in (frogs and turtles like it)
        if (!wet && !bad && m.type != FROG && m.type != TURTLE && speed > 0) {
            const int ax = (int)floorf(m.x + sinf(m.yaw) * 0.6f), az = (int)floorf(m.z + cosf(m.yaw) * 0.6f);
            for (int ay = (int)floorf(m.y + 0.1f), deep = 0; deep < 4; ay--, deep++) {
                const int b = get(ax, ay, az);
                if (isWet(b)) { m.yaw += 3.14159f; nx = m.x; nz = m.z; break; }
                if (b) break;
            }
        }
        bool bumped = false;
        float oldX = m.x, oldZ = m.z;
        if (!blocked(nx, m.y, m.z)) m.x = nx; else bumped = true;
        if (!blocked(m.x, m.y, nz)) m.z = nz; else bumped = true;
        if (bumped && (ground || wet)) m.vy = 7; // hop up one block, or climb out of the water
        m.stride = fabsf(m.x - oldX) + fabsf(m.z - oldZ) > 0.001f ? fmodf(m.stride + dt * (m.hurt > 0 ? 9 : 6), 6.2832f) : 0;
        if (wet && m.vy < 4) { // float and bob, head above the water
            if (m.vy < -2) m.vy = -2; // the water breaks the fall
            if (inWater(m.x, m.y + 0.5f, m.z)) m.vy = m.vy + 14 * dt > 1.5f ? 1.5f : m.vy + 14 * dt;
            else m.vy = m.vy - 3 * dt < -0.4f ? -0.4f : m.vy - 3 * dt;
        } else m.vy -= ((m.type == CHICKEN || m.type == PARROT) && m.vy < 0 ? 6 : 20) * dt; // chickens flutter down
        float ny = m.y + m.vy * dt;
        if (ny < H - 2 && !blocked(m.x, ny, m.z)) m.y = ny;
        else m.vy = 0;
        if (bad && m.type != CREEPER && dist < 1.1f && fabsf(p[1] - m.y) < 1.4f && m.cool <= 0) {
            damage += m.type == ZOMBIE || m.type == SKELETON ? diff + 1 : diff == 3 ? 2 : 1;
            attacker = m.type;
            m.cool = 1.3f;
        }
    }
    return damage;
}
// ---- Limb Pop add-on: hits knock blocky pieces off zombies and skeletons ----
#define LIMB_FILE "sdmc:/3ds/BlockWorld3D/limbpop.on"
static int limbState = -1; // -1 = not checked yet
static bool limbPopOn() {
    if (limbState < 0) {
        FILE *f = fopen(LIMB_FILE, "rb");
        limbState = f != nullptr;
        if (f) fclose(f);
    }
    return limbState == 1;
}
static bool setLimbPop(bool on) {
    if (on) {
        FILE *f = fopen(LIMB_FILE, "wb");
        if (!f) return false;
        fclose(f);
    } else remove(LIMB_FILE);
    limbState = on;
    return true;
}
// Mob::lost has one bit per model box that is gone. returns what popped off, or null
static const char *popLimb(Mob &m) {
    if (!limbPopOn() || (m.type != ZOMBIE && m.type != SKELETON)) return nullptr;
    const unsigned limb[4] = {1u << 5, 1u << 6, 1u << 0, m.type == ZOMBIE ? 6u : 2u}; // two arms, two legs
    int left[4], n = 0;
    for (int i = 0; i < 4; i++)
        if (!(m.lost & limb[i])) left[n++] = i;
    if (!n) return nullptr;
    int i = left[rand() % n];
    m.lost |= limb[i];
    return i < 2 ? "an arm" : "a leg";
}
// the lava around you and the llama spit, drawn with the white tile
const int FXV = 25 * 25 * 12 + 6 * 72 + 64 * 60;
static int fxMesh(Vtx *v, const float *p, float time) {
    int n = 0;
    const float tu = (23 % 4 * 16 + 8) / 64.0f, tv = 1 - (23 / 4 * 16 + 8) / 512.0f;
    auto quad = [&](const float (&c)[4][3], int r, int g, int b) { // both ways round, so it shows from any side
        const int order[12] = {0, 1, 2, 0, 2, 3, 0, 2, 1, 0, 3, 2};
        for (int i : order) v[n++] = {c[i][0], c[i][1], c[i][2], tu, tv, (u8)r, (u8)g, (u8)b, 0};
    };
    if (inNether)
        for (int x = (int)p[0] - 12; x <= (int)p[0] + 12; x++)
            for (int z = (int)p[2] - 12; z <= (int)p[2] + 12; z++) {
                if (!isLava(x + 0.5f, LAVA_TOP - 0.5f, z + 0.5f)) continue;
                const float y = LAVA_TOP - 0.08f, wave = sinf(time * 2 + x * 0.9f + z * 0.6f);
                const float c[4][3] = {{(float)x, y, (float)z}, {(float)x, y, z + 1.0f}, {x + 1.0f, y, z + 1.0f}, {x + 1.0f, y, (float)z}};
                quad(c, 240, 105 + (int)(wave * 35), 25);
            }
    for (const Pool &q : pools) { // poured lava: a glowing puddle
        if (!q.used || inEnd || q.nether != (short)inNether || get(q.x, q.y, q.z) != AIR) continue;
        const float x0 = q.x, x1 = q.x + 1.0f, z0 = q.z, z1 = q.z + 1.0f, y0 = q.y;
        const float y1 = q.y + 0.8f + sinf(time * 2 + q.x + q.z) * 0.04f;
        const float top[4][3] = {{x0, y1, z0}, {x0, y1, z1}, {x1, y1, z1}, {x1, y1, z0}};
        const float front[4][3] = {{x0, y0, z1}, {x1, y0, z1}, {x1, y1, z1}, {x0, y1, z1}};
        const float back[4][3] = {{x0, y0, z0}, {x1, y0, z0}, {x1, y1, z0}, {x0, y1, z0}};
        const float left[4][3] = {{x0, y0, z0}, {x0, y0, z1}, {x0, y1, z1}, {x0, y1, z0}};
        const float right[4][3] = {{x1, y0, z0}, {x1, y0, z1}, {x1, y1, z1}, {x1, y1, z0}};
        quad(top, 255, 130, 25);
        quad(front, 215, 80, 15);
        quad(back, 215, 80, 15);
        quad(left, 190, 65, 10);
        quad(right, 190, 65, 10);
    }
    for (const Spit &s : spits) {
        if (s.life <= 0) continue;
        const float h = 0.08f;
        for (int f = 0; f < 6; f++) {
            const int axis = f / 2, a1 = (axis + 1) % 3, a2 = (axis + 2) % 3;
            const float at[3] = {s.x, s.y, s.z};
            float c[4][3];
            for (int k = 0; k < 4; k++) {
                c[k][axis] = at[axis] + (f & 1 ? h : -h);
                c[k][a1] = at[a1] + (k == 1 || k == 2 ? h : -h);
                c[k][a2] = at[a2] + (k > 1 ? h : -h);
            }
            quad(c, 225, 235, 230);
        }
    }
    return n;
}
// the mob in the crosshair, or -1
static int aimedMob(const float *eye, const float *aim, float reach) {
    int best = -1;
    for (int i = 0; i < MAXMOB; i++) {
        if (i == rideMob || !mobs[i].alive) continue;
        float c[3] = {mobs[i].x - eye[0], mobs[i].y - eye[1], mobs[i].z - eye[2]};
        for (float t = 0.3f; t < reach; t += 0.15f) {
            float x = aim[0] * t - c[0], y = aim[1] * t - c[1], z = aim[2] * t - c[2];
            if (x * x + z * z < 0.25f && y > 0 && y < mobTall[mobs[i].type]) { best = i; reach = t; }
        }
    }
    return best;
}
// builds the little box models, returns the number of vertices
static int mobFrom[MAXMOB + 1]; // where each mob's corners start, for its shadow
static int mobMesh(Vtx *v) {
    int n = 0, fancy = 0;
    for (int i = 0; i < MAXMOB; i++) {
        mobFrom[i] = n;
        const Mob &m = mobs[i];
        if (!m.alive) continue;
        float s = sinf(m.yaw), c = cosf(m.yaw);
        const float headS = sinf(m.headYaw), headC = cosf(m.headYaw);
        float swing = sinf(m.stride) * 0.7f; // the same swing as your character's
        bool clothes = (m.type == FARMER || m.type == PEDDLER) && !m.job &&
                       hypotf(m.x - mobEye[0], m.z - mobEye[1]) < 8 && fancy++ < FANCY;
        const ClothArt *art = nullptr; // the picture on the box being built
        // flyers float up and down, and their wings beat
        const bool flyer = m.type == ALLAY || m.type == BEE;
        const float clock = (osGetTime() % 62832) / 1000.0f + i * 1.7f;
        const float bob = flyer ? sinf(clock * 3) * 0.09f : 0;
        float wing = 0, wingX = 0; // for the box being built: how far the wing is turned, and its hinge
        auto box = [&](float x0, float y0, float z0, float x1, float y1, float z1, int tile, int r = 255, int g = 255, int b = 255, int part = 0) {
            // legs turn at the hips, arms at the shoulders; opposite sides go opposite ways
            const bool golem = m.type == IRONGOLEM; // taller, so it bends higher up
            float pivot = part < 3 ? (golem ? 0.9f : 0.675f) : part < 5 ? (golem ? 1.9f : 1.24f) : golem ? 2.05f : 1.36f; // the head nods at the neck
            float angle = part == 5 ? m.headTilt : part == 1 || part == 4 ? -swing : part ? swing : 0;
            if (golem && (part == 3 || part == 4) && m.peek > 0) angle = -1.8f * m.peek / 0.4f; // both arms fly up
            float as = sinf(angle), ac = cosf(angle);
            const float lo[3] = {x0, y0, z0}, hi[3] = {x1, y1, z1};
            const int uv[6][2] = {{0, 0}, {1, 0}, {1, 1}, {0, 0}, {1, 1}, {0, 1}};
            for (int f = 0; f < 6; f++) {
                int axis = f / 2, a1 = (axis + 1) % 3, a2 = (axis + 2) % 3;
                u8 light = axis == 1 ? (f & 1 ? 255 : 140) : axis == 0 ? 205 : 175;
                int dim = m.hurt > 0 ? 3 : 1; // flashes red when hit
                const bool white = m.type == CREEPER && m.fuse > 0 && (int)(m.fuse * 8) % 2 == 0; // about to blow up
                int cells[3] = {art ? art->cols : 1, art ? 12 : 1, 1}; // pixels along x, y, z
                int nu = cells[a1], nv = cells[a2];
                for (int i = 0; i < nu; i++)
                for (int j = 0; j < nv; j++) {
                    int cr = r, cg = g, cb = b;
                    // pixels of one color in a row are drawn as one piece, which saves a lot of corners
                    int wide = 1, high = 1;
                    auto pixel = [&](int i, int j) {
                        int at[3] = {0, 0, 0};
                        at[a1] = i; at[a2] = j;
                        int col = axis == 0 ? (f & 1 ? art->cols - 1 : 0) : f == 4 ? art->cols - 1 - at[0] : at[0];
                        int row = axis == 1 ? (f & 1 ? 0 : 11) : 11 - at[1];
                        return (f == 4 ? art->back : art->front)[row][col];
                    };
                    if (art) {
                        const char ch = pixel(i, j);
                        if (axis == 0) { // side faces: the rows go along i
                            if (i > 0 && pixel(i - 1, j) == ch) continue;
                            while (i + wide < nu && pixel(i + wide, j) == ch) wide++;
                        } else {
                            if (j > 0 && pixel(i, j - 1) == ch) continue;
                            while (j + high < nv && pixel(i, j + high) == ch) high++;
                        }
                        for (auto &k : clothColors)
                            if (k.ch == ch) { cr = k.r; cg = k.g; cb = k.b; }
                    }
                    for (int q = 0; q < 6; q++) {
                        float pt[3];
                        pt[axis] = (f & 1) ? hi[axis] : lo[axis];
                        pt[a1] = lo[a1] + (hi[a1] - lo[a1]) * (i + uv[q][0] * wide) / nu;
                        pt[a2] = lo[a2] + (hi[a2] - lo[a2]) * (j + uv[q][1] * high) / nv;
                        if (part) {
                            float dy = pt[1] - pivot, pz = pt[2];
                            pt[1] = pivot + dy * ac - pz * as;
                            pt[2] = dy * as + pz * ac;
                        }
                        if (wing != 0) {
                            const float dx = pt[0] - wingX, ws = sinf(wing), wc = cosf(wing);
                            if (m.type == ALLAY) { // sweeps back and forth
                                const float dz = pt[2] + 0.22f;
                                pt[0] = wingX + dx * wc + dz * ws;
                                pt[2] = -0.22f - dx * ws + dz * wc;
                            } else { // the bee's beat up and down
                                const float dy = pt[1] - 0.47f;
                                pt[0] = wingX + dx * wc - dy * ws;
                                pt[1] = 0.47f + dx * ws + dy * wc;
                            }
                        }
                        if (part == 5) { // and turns left and right
                            float hx = pt[0], hz = pt[2];
                            pt[0] = hx * headC + hz * headS;
                            pt[2] = hz * headC - hx * headS;
                        }
                        v[n++] = {m.x + pt[0] * c + pt[2] * s, m.y + bob + pt[1], m.z - pt[0] * s + pt[2] * c,
                                  (tile % 4 * 16 + 0.01f + uv[q][0] * 15.98f) / 64,
                                  1 - (tile / 4 * 16 + 0.01f + uv[q][1] * 15.98f) / 512, (u8)(white ? 255 : light * cr / 255), (u8)(white ? 255 : light * cg / 255 / dim), (u8)(white ? 255 : light * cb / 255 / dim), 0};
                    }
                }
            }
        };
        if (models[m.type].n) { // new mobs: tinted white tile
            for (int k = 0; k < models[m.type].n; k++) {
                if (k < 32 && (m.lost >> k & 1)) continue; // popped off
                const MobBox &q = models[m.type].box[k];
                art = clothes && q.art ? &clothArt[q.art - 1] : nullptr;
                int r = q.r, g = q.g, b = q.b;
                if (m.type == SHEEP) { // job holds the dye: 0 white, 1 red, 2 yellow, 3 pink
                    static const int dye[3][3] = {{172,46,42}, {240,200,40}, {236,150,170}};
                    if (m.job && q.r >= 225 && q.r - q.g == 3) // only the wool, keeping its light and dark tufts
                        r = dye[m.job - 1][0] * q.r / 245, g = dye[m.job - 1][1] * q.r / 245, b = dye[m.job - 1][2] * q.r / 245;
                } else if (m.job == 4 && q.part != 5) { // orange for builders
                    const int shade = (r + g + b) / 3;
                    r = shade * 3 / 2 > 255 ? 255 : shade * 3 / 2, g = shade * 4 / 5, b = shade / 4;
                } else if (m.job == 3 && q.part != 5) { // blue for the fisherman
                    const int shade = (r + g + b) / 3;
                    r = shade / 2, g = shade * 4 / 5, b = shade * 5 / 4 > 255 ? 255 : shade * 5 / 4;
                } else if (m.job && q.part != 5) { // purple robe for the enchanter, green for plain villagers
                    const int shade = (r + g + b) / 3;
                    r = m.job == 1 ? shade * 3 / 4 : shade * 2 / 3;
                    g = m.job == 1 ? shade / 2 : shade;
                    b = m.job == 1 ? (shade * 3 / 2 > 255 ? 255 : shade * 3 / 2) : shade / 2;
                }
                wing = 0;
                const int first = m.type == ALLAY ? 6 : 3; // where the two wings are in the shape
                if (flyer && (k == first || k == first + 1)) {
                    const float side = k == first ? -1.0f : 1.0f;
                    wingX = side * (m.type == ALLAY ? 0.12f : 0.06f);
                    wing = side * (m.type == ALLAY ? 0.35f + sinf(clock * 14) * 0.55f : sinf(clock * 30) * 0.6f);
                }
                box(q.x0, q.y0, q.z0, q.x1, q.y1, q.z1, 23, r, g, b, q.part);
            }
            if (m.job == 4) { // white hard hat and a hammer
                box(-.28f, 1.8f, -.28f, .28f, 1.85f, .32f, 23, 240, 240, 235, 5);
                box(-.22f, 1.85f, -.22f, .22f, 1.99f, .22f, 23, 240, 240, 235, 5);
                box(.28f, .68f, .06f, .33f, .74f, .5f, 23, 125, 85, 45, 4);
                box(.23f, .64f, .5f, .38f, .8f, .62f, 23, 150, 150, 160, 4);
            }
            if (m.job == 3) { // yellow rain hat, fishing rod and line
                box(-.3f, 1.8f, -.3f, .3f, 1.86f, .3f, 23, 235, 195, 50, 5);
                box(-.18f, 1.86f, -.18f, .18f, 1.98f, .18f, 23, 235, 195, 50, 5);
                box(.27f, .82f, .05f, .33f, .88f, 1.15f, 23, 125, 85, 45);
                box(.292f, .25f, 1.13f, .308f, .84f, 1.146f, 23, 230, 230, 230);
            }
        } else {
            box(-0.4f, 0, -0.4f, 0.4f, 0.7f, 0.4f, 0);
            box(-0.24f, 0.36f, 0.4f, -0.1f, 0.5f, 0.42f, 20);    // eyes and mouth
            box(0.1f, 0.36f, 0.4f, 0.24f, 0.5f, 0.42f, 20);
            box(-0.08f, 0.18f, 0.4f, 0.08f, 0.24f, 0.42f, 20);
        }
        if (m.baby > 0) // babies are a little over half size
            for (int k = mobFrom[i]; k < n; k++)
                v[k].x = m.x + (v[k].x - m.x) * 0.55f, v[k].y = m.y + (v[k].y - m.y) * 0.55f, v[k].z = m.z + (v[k].z - m.z) * 0.55f;
    }
    mobFrom[MAXMOB] = n;
    // the village bell, on top of its post. it swings for a moment after you ring it
    if (bellThere && !inNether && !inEnd) {
        const float ring = bellTime > BELL_SECONDS - 2 ? sinf(bellTime * 14) * 0.09f : 0;
        const float u = (23 % 4 * 16 + 8) / 64.0f, w = 1 - (23 / 4 * 16 + 8) / 512.0f;
        auto part = [&](float x0, float y0, float z0, float x1, float y1, float z1, float swing, int r, int g, int b) {
            const float lo[3] = {bellAt[0] + x0 + swing, bellAt[1] + y0, bellAt[2] + z0}, hi[3] = {bellAt[0] + x1 + swing, bellAt[1] + y1, bellAt[2] + z1};
            const int uv[6][2] = {{0, 0}, {1, 0}, {1, 1}, {0, 0}, {1, 1}, {0, 1}};
            for (int f = 0; f < 6; f++) {
                const int axis = f / 2, a1 = (axis + 1) % 3, a2 = (axis + 2) % 3;
                const int light = axis == 1 ? (f & 1 ? 255 : 140) : axis == 0 ? 205 : 175;
                for (int q = 0; q < 6; q++) {
                    float pt[3];
                    pt[axis] = (f & 1) ? hi[axis] : lo[axis];
                    pt[a1] = uv[q][0] ? hi[a1] : lo[a1];
                    pt[a2] = uv[q][1] ? hi[a2] : lo[a2];
                    v[n++] = {pt[0], pt[1], pt[2], u, w, (u8)(light * r / 255), (u8)(light * g / 255), (u8)(light * b / 255), 0};
                }
            }
        };
        part(-.3f, .62f, -.07f, .3f, .72f, .07f, 0, 110, 80, 45);        // wooden beam
        part(-.19f, .18f, -.19f, .19f, .56f, .19f, ring, 245, 195, 55);  // the golden bell
        part(-.25f, .1f, -.25f, .25f, .2f, .25f, ring, 225, 170, 40);    // its wide lip
        part(-.05f, .56f, -.05f, .05f, .62f, .05f, ring, 150, 115, 35);
    }
    return n;
}
}
