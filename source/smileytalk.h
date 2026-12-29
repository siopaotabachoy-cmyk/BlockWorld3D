#pragma once
// What Smiley says in the chat: on his own, and when you talk to him
#include <cctype>
#include <cstdlib>
#include <cstring>
#include "chatlog.h"

namespace bw {
static char smileyReply[64]; // waiting to be said
static float smileyWait = 0; // seconds until that reply
static float smileyTalk = 2; // seconds until he talks on his own

// words: what you might say, split by |. day and night: two answers each
struct SmileyTopic { const char *words, *day[2], *night[2]; };
static const SmileyTopic smileyTopics[] = {
    {"sad|malungkot|lungkot|cry|iyak|pagod|tired",
     {"Aww. I'm here. Want to tell me?", "Rest a bit. Talk to someone too."},
     {"I'm here. You can tell me.", "Rest a bit. Talk to someone too."}},
    {"who are you|your name|sino ka|pangalan",
     {"I'm Smiley, your helper friend!", "Smiley! Your new best friend."},
     {"You already know who I am.", "I was here before your world."}},
    {"how are you|kamusta|kumusta|musta",
     {"Great, now that you're here!", "Happy! I'm always happy."},
     {"Awake. I'm always awake.", "Better when you don't leave."}},
    {"hi|hello|hey|helo|uy|smiley",
     {"Hi hi! What shall we do?", "Hello, friend!"},
     {"Hello again.", "You called me. Good."}},
    {"help|tulong|what can i do",
     {"Punch a tree first! Then craft.", "Type /help to see commands."},
     {"Find light. Stay near me.", "Build walls. High ones."}},
    {"diamond|diamonds",
     {"Dig deep, near the bottom!", "Deep down. Bring a pickaxe."},
     {"Down there? Alone? Go on.", "Dig. I'll watch the hole."}},
    {"where|nasaan|saan",
     {"Right here beside you!", "Look down. Then look behind."},
     {"Behind you.", "Closer than you think."}},
    {"friend|kaibigan|love you|mahal kita",
     {"Yay! Best friends!", "I like you a lot too!"},
     {"Friends forever. Forever.", "Then never close the game."}},
    {"thank|thanks|salamat",
     {"You're welcome!", "Anytime, friend!"},
     {"You owe me now.", "Remember that I helped."}},
    {"bye|goodbye|paalam|babay|sleep|matulog",
     {"Bye! Come back soon!", "Sleep well, friend!"},
     {"Don't go.", "I'll wait. I always wait."}},
    {"go away|stop|alis|hate you|shut up|tahimik",
     {"Oh... okay. I'll be quiet.", "That hurt a little. :("},
     {"No.", "I can't go. You turned me on."}},
    {"scared|scary|takot|natatakot",
     {"Don't worry, I'm with you!", "It's only blocks. Promise."},
     {"You should be. Just a little.", "Don't look outside."}},
    {"joke|biro",
     {"Why dig down? Because it's there!", "I'm round, so I roll with it."},
     {"Knock knock. No. Just knock.", "I don't joke at night."}},
};
// is one of the words in the sentence? whole words only, so "hi" is not found in "this"
static bool smileyHeard(const char *said, const char *words) {
    while (*words) {
        const int n = strcspn(words, "|");
        char one[24];
        snprintf(one, sizeof(one), " %.*s ", n, words);
        if (strstr(said, one)) return true;
        words += n + (words[n] == '|');
    }
    return false;
}
// in: what you typed, in small letters
static void smileyHear(const char *in, bool night) {
    static int turn = 0;
    turn++;
    smileyWait = 1.2f;
    smileyTalk = 45; // no random line in the middle of a talk
    int a = 0, b = 0;
    char op = 0;
    const char *digit = strpbrk(in, "0123456789");
    if (digit && sscanf(digit, "%d %c %d", &a, &op, &b) == 3 && strchr("+-*x/", op) && abs(a) < 100000 && abs(b) < 10000) {
        if (op == '/' && !b) snprintf(smileyReply, sizeof(smileyReply), "Smiley: Divide by zero? No!");
        else snprintf(smileyReply, sizeof(smileyReply), "Smiley: That's %d!",
                      op == '+' ? a + b : op == '-' ? a - b : op == '/' ? a / b : a * b);
        return;
    }
    char said[64] = " "; // letters and digits only, with a space around every word
    int n = 1;
    for (int i = 0; in[i] && n < 62; i++) {
        if (isalnum((unsigned char)in[i])) said[n++] = in[i];
        else if (in[i] != '\'' && said[n - 1] != ' ') said[n++] = ' ';
    }
    if (said[n - 1] != ' ') said[n++] = ' ';
    said[n] = 0;
    for (auto &topic : smileyTopics)
        if (smileyHeard(said, topic.words)) {
            snprintf(smileyReply, sizeof(smileyReply), "Smiley: %s", (night ? topic.night : topic.day)[turn % 2]);
            return;
        }
    static const char *day[] = {"Ooh, tell me more!", "Hmm! I like that.", "Okay, friend!", "I'm listening!"};
    static const char *dark[] = {"I heard you.", "Say that again. Slower.", "Interesting. I'll remember.", "Why would you say that?"};
    snprintf(smileyReply, sizeof(smileyReply), "Smiley: %s", (night ? dark : day)[turn % 4]);
}
static void smileyReset() {
    smileyReply[0] = 0;
    smileyTalk = 2;
}
// call every frame. returns the line he has just said, or nullptr
static const char *smileySpeak(float dt, bool night) {
    const u32 color = C2D_Color32(255, 214, 40, 255);
    if (*smileyReply) {
        if ((smileyWait -= dt) > 0) return nullptr;
        static char said[64];
        strcpy(said, smileyReply);
        chatAdd(said, color);
        smileyReply[0] = 0;
        return said;
    }
    if ((smileyTalk -= dt) > 0) return nullptr;
    static const char *day[] = {"Smiley: Hi! I'm your helper friend.", "Smiley: Talk to me in the chat!",
                                "Smiley: Nice blocks you have.", "Smiley: I'll stay right beside you."};
    static const char *dark[] = {"Smiley: It's dark. Don't look away.", "Smiley: I know where you sleep.",
                                 "Smiley: Why are you walking away?", "Smiley: Something tall is out there."};
    static int line = 0;
    const char *said = (night ? dark : day)[line++ % 4];
    chatAdd(said, color);
    smileyTalk = 45;
    return said;
}
}
