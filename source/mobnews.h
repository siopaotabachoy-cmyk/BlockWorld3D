#pragma once
// Mob News: nearby mobs talk in the chat. Include after mobs.h and smiley.h
namespace bw {
#define MOBNEWS_OWN "sdmc:/3ds/BlockWorld3D/mobnews.own" // there once it is bought
#define MOBNEWS_FILE "sdmc:/3ds/BlockWorld3D/mobnews.on" // there while it is turned on
static int newsState = -1; // -1 = not checked yet
static bool mobNewsOn() {
    if (newsState < 0) {
        FILE *f = fopen(MOBNEWS_FILE, "rb");
        newsState = f != nullptr;
        if (f) fclose(f);
    }
    return newsState == 1;
}
static bool setMobNews(bool on) {
    if (on) {
        FILE *f = fopen(MOBNEWS_FILE, "wb");
        if (!f) return false;
        fclose(f);
    } else remove(MOBNEWS_FILE);
    newsState = on;
    return true;
}
static bool mobNewsOwned() {
    FILE *f = fopen(MOBNEWS_OWN, "rb");
    if (f) fclose(f);
    return f != nullptr;
}
static bool setMobNewsOwned(bool owned) {
    if (!owned) return !remove(MOBNEWS_OWN);
    FILE *f = fopen(MOBNEWS_OWN, "wb");
    if (!f) return false;
    fclose(f);
    return true;
}
struct MobTalk { int type; const char *idle[3], *hit; };
static const MobTalk mobTalks[] = {
    {ZOMBIE, {"Brains... or bread. Either one.", "I only walk like this on Mondays.", "Has anyone seen my other shoe?"}, "Hey! I just got put together!"},
    {SKELETON, {"I've got a bone to pick with you.", "No skin, no worries.", "I was aiming at that tree. Really."}, "Careful! I rattle apart!"},
    {SPIDER, {"Eight legs and still late.", "I'm not creepy. You're creepy.", "Got any flies?"}, "Not the legs!"},
    {SLIME, {"Boing. Boing. Boing.", "I'm mostly snack-shaped.", "Don't step in me."}, "Splat! Rude!"},
    {PIG, {"Is that a carrot? Is it for me?", "Mud is a lifestyle.", "I rolled in something great."}, "Oink! What did I do?"},
    {SHEEP, {"Baa. That's my whole opinion.", "No haircuts today, please.", "I counted myself. I fell asleep."}, "Baa-d manners!"},
    {COW, {"Moo-ve over, you're on my grass.", "I've been thinking about hay.", "No, you can't have my milk."}, "Moo! Watch it!"},
    {CHICKEN, {"I laid this egg myself.", "Which came first? Me. Obviously.", "Cluck if you agree."}, "BAWK! Help!"},
    {CAT, {"You may look. No touching.", "I knocked something over. Enjoy.", "Feed me, tall one."}, "Hiss! Unforgivable."},
    {FOX, {"I didn't take your snack. Probably.", "Look at this tail. Fluffy.", "I nap in odd places."}, "Yip! Not the tail!"},
    {FARMER, {"Those crops won't water themselves.", "Diamonds first, then we talk.", "Lovely day for potatoes."}, "Hrmm! Not the farmer!"},
    {PEDDLER, {"Special price, only for you.", "I walked very far to sell this.", "Looking is free. Barely."}, "No discount for you now!"},
};
static void updateMobNews(float dt, const float *p) {
    static float wait = 6, quiet = 0;
    static bool wasHurt[MAXMOB];
    static int turn = 0;
    wait -= dt;
    quiet -= dt;
    int count = 0;
    const MobTalk *talk[MAXMOB];
    const char *line = nullptr;
    const MobTalk *who = nullptr;
    for (int i = 0; i < MAXMOB; i++) {
        const Mob &m = mobs[i];
        const bool hurt = m.alive && m.hurt > 0, fresh = hurt && !wasHurt[i];
        wasHurt[i] = hurt;
        if (!m.alive || hypotf(m.x - p[0], m.z - p[2]) > 9) continue;
        for (auto &t : mobTalks)
            if (t.type == m.type) {
                if (fresh && quiet <= 0) { who = &t; line = t.hit; }
                talk[count++] = &t;
            }
    }
    if (!line && wait <= 0 && count) {
        who = talk[rand() % count];
        line = who->idle[turn++ % 3];
    }
    if (!line) return;
    char name[16], text[64];
    snprintf(name, sizeof(name), "%s:", mobNames[who->type]);
    name[0] = toupper((unsigned char)name[0]);
    snprintf(text, sizeof(text), " %s", line);
    const bool hostile = who->type == ZOMBIE || who->type == SKELETON || who->type == SPIDER || who->type == SLIME;
    chatAdd(text, C2D_Color32(255, 255, 255, 255), name, hostile ? C2D_Color32(255, 85, 85, 255) : C2D_Color32(85, 255, 85, 255));
    wait = 14;
    quiet = 3; // one complaint at a time
}
}
