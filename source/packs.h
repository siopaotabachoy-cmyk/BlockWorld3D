#pragma once
// Which add-ons each world uses. Every imported add-on gets its own folder in mods/packs
#include <dirent.h>
#include <cstdio>
#include <cstring>
#include <cctype>
#include <string>
#include <vector>
#include <algorithm>

#define MODS_DIR "sdmc:/3ds/BlockWorld3D/mods" // Mod Maker blocks (and imports from older versions)
#define PACKS_DIR MODS_DIR "/packs"

struct WorldPicks { bool painted = false; int critters = 0; std::vector<std::string> packs; };
static std::vector<std::string> worldDirs; // folders the open world loads from
static unsigned worldSeed = 0;         // the open world
static int worldCritters = -1;             // one bit per critter, -1 = older world (use the Market choice)

// folder name for an add-on, made from its file name or link
static std::string packName(std::string from) {
    from = from.substr(0, from.find_first_of("?#"));
    from = from.substr(from.find_last_of('/') + 1);
    from = from.substr(0, from.find_last_of('.'));
    if (from.size() > 24) from.resize(24);
    for (char &c : from)
        if (!isalnum((unsigned char)c) && c != ' ' && c != '-' && c != '_') c = '_';
    return from.empty() ? "addon" : from;
}
static std::vector<std::string> listPacks() {
    std::vector<std::string> found;
    if (DIR *dir = opendir(PACKS_DIR)) {
        while (dirent *e = readdir(dir))
            if (e->d_name[0] != '.') found.push_back(e->d_name);
        closedir(dir);
    }
    std::sort(found.begin(), found.end());
    return found;
}
static void picksPath(char *out, size_t size, unsigned seed) {
    snprintf(out, size, "sdmc:/3ds/BlockWorld3D/w%u.mods", seed);
}
static void savePicks(unsigned seed, const WorldPicks &p) {
    char path[64];
    picksPath(path, sizeof(path), seed);
    if (FILE *f = fopen(path, "w")) {
        fprintf(f, "%d %d\n", p.painted ? 1 : 0, p.critters);
        for (auto &name : p.packs) fprintf(f, "%s\n", name.c_str());
        fclose(f);
    }
}
// call before runWorld. noMods is only used by worlds made before this choice existed
static void useWorld(unsigned seed, bool noMods) {
    worldDirs.clear();
    worldSeed = seed;
    worldCritters = -1;
    char path[64], line[64];
    picksPath(path, sizeof(path), seed);
    FILE *f = fopen(path, "r");
    if (!f) {
        if (!noMods) worldDirs.push_back(MODS_DIR);
        return;
    }
    int painted = 0, critters = 0;
    if (fgets(line, sizeof(line), f) && sscanf(line, "%d %d", &painted, &critters) == 2) {
        while (fgets(line, sizeof(line), f)) {
            line[strcspn(line, "\r\n")] = 0;
            if (*line) worldDirs.push_back(std::string(PACKS_DIR) + "/" + line);
        }
        if (painted) worldDirs.push_back(MODS_DIR); // last, so your own blocks win
    }
    worldCritters = critters;
    fclose(f);
}
