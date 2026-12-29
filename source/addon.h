#pragma once
// Turns the block textures in a .mcpack / .mcaddon / .zip into the game's mods/block#.bin files
#include <png.h>
#include <zlib.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cctype>
#include <algorithm>
#include "mobpack.h"

struct AddonTile { int tile; const char *name; }; // earlier names for a tile win
static const AddonTile addonTiles[] = {
    {0, "grass_top"}, {0, "grass_block_top"},
    {1, "grass_side_carried"}, {1, "grass_side"}, {1, "grass_block_side"},
    {2, "dirt"}, {3, "stone"}, {4, "log_oak"}, {4, "oak_log"},
    {5, "leaves_oak_carried"}, {5, "leaves_oak"}, {5, "oak_leaves"},
    {6, "log_oak_top"}, {6, "oak_log_top"}, {7, "planks_oak"}, {7, "oak_planks"}, {8, "sand"},
};
const int ADDON_NAMES = sizeof(addonTiles) / sizeof(addonTiles[0]);
struct AddonResult { unsigned char pix[9][768]; int rank[9]; };

static unsigned le16(const unsigned char *p) { return p[0] | p[1] << 8; }
static unsigned le32(const unsigned char *p) { return le16(p) | (unsigned)le16(p + 2) << 16; }

// 24 or 32 bit TGA, plain or run-length. returns RGBA or nullptr
static unsigned char *readTga(const unsigned char *b, size_t len, int &w, int &h) {
    if (len < 18) return nullptr;
    int type = b[2], bytes = b[16] / 8;
    w = le16(b + 12); h = le16(b + 14);
    if ((type != 2 && type != 10) || (bytes != 3 && bytes != 4) || w < 1 || h < 1 || w > 2048 || h > 4096) return nullptr;
    unsigned char *out = (unsigned char *)malloc((size_t)w * h * 4);
    if (!out) return nullptr;
    size_t p = 18 + b[0];
    int i = 0, run = 0;
    bool repeat = false;
    while (i < w * h) {
        if (type == 10 && !run) {
            if (p >= len) break;
            repeat = b[p] & 128;
            run = (b[p++] & 127) + 1;
        }
        if (p + bytes > len) break;
        int x = i % w, y = (b[17] & 32) ? i / w : h - 1 - i / w;
        unsigned char *o = out + ((size_t)y * w + x) * 4;
        o[0] = b[p + 2]; o[1] = b[p + 1]; o[2] = b[p]; o[3] = bytes == 4 ? b[p + 3] : 255;
        i++;
        if (type == 2) p += bytes;
        else if (!--run || !repeat) p += bytes;
    }
    if (i < w * h) { free(out); return nullptr; }
    return out;
}
static unsigned char *readPng(const unsigned char *b, size_t len, int &w, int &h) {
    png_image img;
    memset(&img, 0, sizeof(img));
    img.version = PNG_IMAGE_VERSION;
    if (!png_image_begin_read_from_memory(&img, b, len)) return nullptr;
    img.format = PNG_FORMAT_RGBA;
    w = img.width; h = img.height;
    unsigned char *out = w <= 2048 && h <= 4096 ? (unsigned char *)malloc(PNG_IMAGE_SIZE(img)) : nullptr;
    if (!out || !png_image_finish_read(&img, nullptr, out, 0, nullptr)) { free(out); png_image_free(&img); return nullptr; }
    return out;
}
// shrinks to 16x16 RGB (the top square of animated textures)
static void addTexture(AddonResult &r, int rank, const unsigned char *data, size_t len, bool tga) {
    int tile = addonTiles[rank].tile, w, h;
    if (r.rank[tile] <= rank) return;
    unsigned char *img = tga ? readTga(data, len, w, h) : readPng(data, len, w, h);
    if (!img) return;
    int side = w < h ? w : h;
    for (int y = 0; y < 16; y++)
        for (int x = 0; x < 16; x++) {
            const unsigned char *q = img + ((size_t)(y * side / 16) * w + x * side / 16) * 4;
            int c[3] = {q[0], q[1], q[2]}, a = q[3];
            bool grey = abs(c[0] - c[1]) < 8 && abs(c[1] - c[2]) < 8;
            bool mask = tga && tile == 1; // there the see-through value marks what to colour
            if ((tile == 0 || tile == 1 || tile == 5) && grey && (!mask || a > 0)) { // grey textures get coloured
                const int green[3] = {105, 180, 60};
                for (int k = 0; k < 3; k++) c[k] = c[k] * green[k] / 255;
            }
            if (!mask && a < 128) { c[0] = tile == 5 ? 40 : 0; c[1] = tile == 5 ? 80 : 0; c[2] = tile == 5 ? 30 : 0; }
            for (int k = 0; k < 3; k++) r.pix[tile][(y * 16 + x) * 3 + k] = c[k];
        }
    r.rank[tile] = rank;
    free(img);
}
// walks a zip held in memory. add-ons can hold more packs inside
static std::vector<PackFile> mobFiles; // files that may describe a mob
static size_t mobBytes = 0;
static int addonMobs = 0;          // mobs saved by the last convertAddon
static bool addonPat = false;      // the last add-on was a patting one
const int PAT_FRAMES = 5, PAT_TEX = 64, ICON_TEX = 32;
static std::vector<unsigned char> iconFile; // the add-on's own picture
static bool readAt(FILE *f, size_t at, void *out, size_t n) {
    return !fseek(f, (long)at, SEEK_SET) && fread(out, 1, n, f) == n;
}
// unpacks the zip entry that starts at the file's position, a piece at a time, into memory (out) or into a file (to)
static bool unpack(FILE *f, unsigned method, size_t size, size_t full, unsigned char *out, FILE *to) {
    static unsigned char in[2][32768], temp[2][32768]; // one set for each depth of pack
    int set = to ? 0 : 1;
    if (method == 0) {
        if (size != full) return false;
    } else if (method != 8) return false;
    z_stream s;
    memset(&s, 0, sizeof(s));
    if (method == 8 && inflateInit2(&s, -15) != Z_OK) return false;
    size_t left = size, made = 0;
    int state = Z_OK;
    bool ok = true;
    while (ok && state != Z_STREAM_END && (left || s.avail_in || (method == 8 && made < full))) {
        if (!s.avail_in && left) {
            size_t n = left < sizeof(in[0]) ? left : sizeof(in[0]);
            if (fread(in[set], 1, n, f) != n) { ok = false; break; }
            left -= n;
            s.next_in = in[set]; s.avail_in = n;
        }
        size_t got;
        unsigned char *from;
        if (method == 0) { from = s.next_in; got = s.avail_in; s.avail_in = 0; }
        else {
            s.next_out = temp[set]; s.avail_out = sizeof(temp[0]);
            state = inflate(&s, Z_NO_FLUSH);
            if (state != Z_OK && state != Z_STREAM_END) { ok = false; break; }
            from = temp[set]; got = sizeof(temp[0]) - s.avail_out;
        }
        if (got > full - made) ok = false;
        else if (out) memcpy(out + made, from, got);
        else ok = fwrite(from, 1, got, to) == got;
        made += got;
    }
    if (method == 8) inflateEnd(&s);
    return ok && made == full;
}
// walks a zip on the SD card without loading all of it. add-ons can hold more packs inside
static bool scanZip(AddonResult &r, FILE *zip, const char *dir, int depth) {
    if (fseek(zip, 0, SEEK_END)) return false;
    long length = ftell(zip);
    if (length < 22) return false;
    size_t len = length, tail = len < 66000 ? len : 66000;
    std::vector<unsigned char> end(tail);
    if (!readAt(zip, len - tail, end.data(), tail)) return false;
    size_t e = tail - 22;
    while (le32(&end[e]) != 0x06054b50) {
        if (!e) return false;
        e--;
    }
    size_t p = le32(&end[e + 16]);
    for (int n = le16(&end[e + 10]); n > 0; n--) {
        unsigned char h[46];
        if (p > len || len - p < 46 || !readAt(zip, p, h, 46) || le32(h) != 0x02014b50) break;
        unsigned method = le16(h + 10);
        size_t size = le32(h + 20), full = le32(h + 24), nameLen = le16(h + 28), at = le32(h + 42);
        if (len - p - 46 < nameLen) break;
        char name[256] = "";
        if (nameLen < sizeof(name)) {
            if (fread(name, 1, nameLen, zip) != nameLen) break;
            for (size_t i = 0; i < nameLen; i++) name[i] = tolower((unsigned char)name[i]);
        }
        p += 46 + nameLen + le16(h + 30) + le16(h + 32);

        const char *ext = strrchr(name, '.'), *slash = strrchr(name, '/');
        if (!ext) continue;
        const char *base = slash ? slash + 1 : name;
        bool icon = iconFile.empty() && (!strcmp(base, "pack_icon.png") || !strcmp(base, "pack.png") || !strcmp(base, "logo.png"));
        bool nested = depth < 1 && (!strcmp(ext, ".mcpack") || !strcmp(ext, ".zip"));
        bool tga = !strcmp(ext, ".tga");
        int rank = -1;
        if (slash && (tga || !strcmp(ext, ".png")) && (strstr(name, "textures/blocks/") || strstr(name, "textures/block/")))
            for (int i = 0; i < ADDON_NAMES && rank < 0; i++)
                if (strlen(addonTiles[i].name) == (size_t)(ext - slash - 1) && !strncmp(slash + 1, addonTiles[i].name, ext - slash - 1))
                    rank = i;
        bool mobFile = !icon && rank < 0 && !nested &&
            ((!strcmp(ext, ".json") && (strstr(name, "entity") || strstr(name, "entities/") || strstr(name, "model") || strstr(name, "geo") || strstr(name, "blocks/") || strstr(name, "terrain_texture"))) ||
             ((tga || !strcmp(ext, ".png")) && strstr(name, "textures/") &&
              !strstr(name, "textures/items/") && !strstr(name, "textures/ui/")));
        if (!nested && rank < 0 && !mobFile && !icon) continue;

        unsigned char local[30];
        if (at > len || len - at < 30 || !readAt(zip, at, local, 30)) continue;
        size_t start = at + 30 + le16(local + 26) + le16(local + 28);
        if (start > len || size > len - start || fseek(zip, (long)start, SEEK_SET)) continue;
        if (nested) { // unpack the inner pack to the SD card, then read it the same way
            std::string temp = std::string(dir) + "/inner.tmp";
            if (FILE *t = fopen(temp.c_str(), "w+b")) {
                if (unpack(zip, method, size, full, nullptr, t)) scanZip(r, t, dir, depth + 1);
                fclose(t);
                remove(temp.c_str());
            }
            continue;
        }
        if (full > 4 * 1024 * 1024) continue;
        if (mobFile && (mobFiles.size() >= 1200 || mobBytes + full > 12 * 1024 * 1024)) continue;
        unsigned char *data = (unsigned char *)malloc(full ? full : 1);
        if (!data) continue;
        bool ok = unpack(zip, method, size, full, data, nullptr);
        if (ok && icon) iconFile.assign(data, data + full);
        else if (ok && mobFile) { mobFiles.push_back({name, std::vector<unsigned char>(data, data + full)}); mobBytes += full; }
        else if (ok) addTexture(r, rank, data, full, tga);
        free(data);
    }
    return true;
}
static bool saveMob(const char *path, const std::vector<PetVtx> &shape, const PackFile &skin) {
    int w, h;
    bool tga = skin.name.find(".tga") != std::string::npos;
    unsigned char *img = tga ? readTga(skin.data.data(), skin.data.size(), w, h) : readPng(skin.data.data(), skin.data.size(), w, h);
    if (!img) return false;
    static unsigned char small[PET_TEX * PET_TEX * 4];
    for (int y = 0; y < PET_TEX; y++)
        for (int x = 0; x < PET_TEX; x++) {
            memcpy(small + (y * PET_TEX + x) * 4, img + ((size_t)(y * h / PET_TEX) * w + x * w / PET_TEX) * 4, 4);
            unsigned char *a = small + (y * PET_TEX + x) * 4 + 3;
            if (tga && *a) *a = 255; // mob skins in TGA use this value for colouring
        }
    free(img);
    FILE *f = fopen(path, "wb");
    if (!f) return false;
    unsigned n = shape.size();
    bool ok = fwrite("BWM2", 4, 1, f) == 1 && fwrite(&n, 4, 1, f) == 1 &&
              fwrite(shape.data(), sizeof(PetVtx), n, f) == n && fwrite(small, sizeof(small), 1, f) == 1;
    fclose(f);
    return ok;
}
// "pack:the_big_cat" becomes "The big cat"
static std::string mobName(const J *id) {
    if (!id) return "Add-on mob";
    std::string n = id->s.substr(id->s.find(':') + 1);
    for (char &c : n) if (c == '_' || c == '.') c = ' ';
    if (!n.empty()) n[0] = toupper((unsigned char)n[0]);
    if (n.size() > 30) n.resize(30);
    return n.empty() ? "Add-on mob" : n;
}
static void saveName(const char *dir, int slot, const std::string &name) {
    char path[128];
    snprintf(path, sizeof(path), "%s/mob%d.txt", dir, slot);
    if (FILE *f = fopen(path, "w")) { fputs(name.c_str(), f); fclose(f); }
}
// patting add-ons: keep their pictures of the hand, the game does the patting itself
static bool savePatHand(const char *dir, const J *tex) {
    static unsigned char out[PAT_FRAMES][PAT_TEX * PAT_TEX * 4];
    for (int k = 0; k < PAT_FRAMES; k++) {
        char key[12];
        snprintf(key, sizeof(key), "frame_%d", k);
        const J *t = tex->get(key);
        const PackFile *file = t ? findFile(mobFiles, lower(t->s) + ".png") : nullptr;
        int w, h;
        unsigned char *img = file ? readPng(file->data.data(), file->data.size(), w, h) : nullptr;
        if (!img) return false;
        for (int y = 0; y < PAT_TEX; y++)
            for (int x = 0; x < PAT_TEX; x++)
                memcpy(out[k] + (y * PAT_TEX + x) * 4, img + ((size_t)(y * h / PAT_TEX) * w + x * w / PAT_TEX) * 4, 4);
        free(img);
    }
    char path[128];
    snprintf(path, sizeof(path), "%s/pat.bin", dir);
    FILE *f = fopen(path, "wb");
    if (!f) return false;
    bool ok = fwrite(out, sizeof(out), 1, f) == 1;
    fclose(f);
    return ok;
}
static bool mentions(const J &j, const char *word) {
    if (j.s.find(word) != std::string::npos) return true;
    for (auto &c : j.kids) if (mentions(c, word)) return true;
    return false;
}
// scary = its behaviour file makes it go after players
static bool isHostile(const std::string &id) {
    for (auto &f : mobFiles) {
        J j;
        if (f.name.find("entities/") == std::string::npos || !parseFile(f, j)) continue;
        const J *e = j.get("minecraft:entity"), *d = e ? e->get("description") : nullptr;
        const J *found = d ? d->get("identifier") : nullptr;
        if (!found || found->s != id) continue;
        auto hunts = [](const J *list) {
            if (list) for (auto &c : list->kids)
                if (!c.key.compare(0, 45, "minecraft:behavior.nearest_attackable_target") && mentions(c, "player")) return true;
            return false;
        };
        if (hunts(e->get("components"))) return true;
        if (const J *groups = e->get("component_groups"))
            for (auto &g : groups->kids) if (hunts(&g)) return true;
        return false;
    }
    return false;
}
// furniture = its behaviour file has no way to walk around. without that file, go by the name
static bool isFurniture(const std::string &id) {
    for (auto &f : mobFiles) {
        J j;
        if (f.name.find("entities/") == std::string::npos || !parseFile(f, j)) continue;
        const J *e = j.get("minecraft:entity"), *d = e ? e->get("description") : nullptr;
        const J *found = d ? d->get("identifier") : nullptr;
        if (!found || found->s != id) continue;
        auto walks = [](const J *list) {
            if (list) for (auto &c : list->kids) if (!c.key.compare(0, 20, "minecraft:navigation")) return true;
            return false;
        };
        if (walks(e->get("components"))) return false;
        if (const J *groups = e->get("component_groups"))
            for (auto &g : groups->kids) if (walks(&g)) return false;
        return true;
    }
    static const char *words[] = {"chair", "table", "sofa", "couch", "desk", "shelf", "lamp", "cabinet", "bench", "stool",
                                  "wardrobe", "crib", "stroller", "toybox", "baby_holder", "fridge", "toilet", "sink", "bathtub", "television", "furniture", "dresser"};
    std::string n = lower(id);
    for (const char *w : words) if (n.find(w) != std::string::npos) return true;
    return false;
}
static void clearMobFiles(const char *dir) { // a new download replaces the earlier mobs
    for (int i = 0; i < PET_TYPES; i++)
        for (const char *ext : {"bin", "txt", "fur", "bad"}) {
            char old[128];
            snprintf(old, sizeof(old), "%s/mob%d.%s", dir, i, ext);
            remove(old);
        }
}
// furniture made as custom blocks: becomes furniture items too
static void convertBlocks(const char *dir, int &saved) {
    J terrain;
    const PackFile *list = findFile(mobFiles, "terrain_texture.json");
    if (!list || !parseFile(*list, terrain)) return;
    const J *data = terrain.get("texture_data");
    if (!data) return;
    for (auto &f : mobFiles) {
        if (saved >= PET_TYPES) return;
        J j;
        if (f.name.find("blocks/") == std::string::npos || f.name.find(".json") == std::string::npos || !parseFile(f, j)) continue;
        const J *b = j.get("minecraft:block"), *d = b ? b->get("description") : nullptr, *c = b ? b->get("components") : nullptr;
        const J *id = d ? d->get("identifier") : nullptr;
        const J *geo = c ? c->get("minecraft:geometry") : nullptr, *mats = c ? c->get("minecraft:material_instances") : nullptr;
        if (!id || !geo || !mats || mats->kids.empty()) continue;
        if (geo->type == '{') geo = geo->get("identifier");
        const J *mat = mats->get("*") ? mats->get("*") : &mats->kids[0];
        const J *key = mat->get("texture");
        const J *entry = key ? data->get(key->s.c_str()) : nullptr;
        const J *t = entry ? entry->get("textures") : nullptr;
        if (t && t->type == '[') t = t->kids.empty() ? nullptr : &t->kids[0];
        if (t && t->type == '{') t = t->get("path");
        if (!geo || !t) continue;
        const PackFile *skin = findFile(mobFiles, lower(t->s) + ".png");
        if (!skin) skin = findFile(mobFiles, lower(t->s) + ".tga");
        std::vector<PetVtx> shape;
        if (!skin || !findShape(mobFiles, geo->s, shape) || shape.size() >= (size_t)PET_VERTS) continue;
        if (!saved) clearMobFiles(dir);
        char path[128];
        snprintf(path, sizeof(path), "%s/mob%d.bin", dir, saved);
        if (!saveMob(path, shape, *skin)) continue;
        snprintf(path, sizeof(path), "%s/mob%d.fur", dir, saved);
        if (FILE *m = fopen(path, "w")) fclose(m);
        saveName(dir, saved++, mobName(id));
    }
}
static int convertMobs(const char *dir) {
    int saved = 0;
    std::vector<std::string> done; // add-ons often reuse one look for several mobs
    std::vector<std::string> names;
    for (auto &f : mobFiles) {
        J j;
        if (f.name.find(".json") == std::string::npos || !parseFile(f, j)) continue;
        const J *e = j.get("minecraft:client_entity");
        const J *d = e ? e->get("description") : nullptr;
        const J *tex = d ? d->get("textures") : nullptr, *geo = d ? d->get("geometry") : nullptr;
        if (!tex || !geo || tex->kids.empty() || geo->kids.empty()) continue;
        const J *id = d->get("identifier");
        if (id && id->s == "patpat:hand") { // a hand that pats, not a mob
            if (savePatHand(dir, tex)) addonPat = true;
            continue;
        }
        const J *t = tex->get("default") ? tex->get("default") : &tex->kids[0];
        const J *g = geo->get("default") ? geo->get("default") : &geo->kids[0];
        const PackFile *skin = findFile(mobFiles, lower(t->s) + ".png");
        if (!skin) skin = findFile(mobFiles, lower(t->s) + ".tga");
        std::vector<PetVtx> shape;
        std::string look = lower(t->s) + "|" + g->s;
        std::string name = mobName(id);
        auto same = std::find(done.begin(), done.end(), look);
        if (same != done.end()) { // same mob again: the fullest name is usually the real one
            size_t k = same - done.begin();
            if (name.size() > names[k].size()) { names[k] = name; saveName(dir, k, name); }
            continue;
        }
        if (saved >= PET_TYPES) continue;
        if (!skin || !findShape(mobFiles, g->s, shape) || shape.size() >= (size_t)PET_VERTS) continue; // too detailed
        if (!saved) clearMobFiles(dir);
        char path[128];
        snprintf(path, sizeof(path), "%s/mob%d.bin", dir, saved);
        if (saveMob(path, shape, *skin)) {
            if (id && isHostile(id->s)) {
                snprintf(path, sizeof(path), "%s/mob%d.bad", dir, saved);
                if (FILE *m = fopen(path, "w")) fclose(m);
            } else if (id && isFurniture(id->s)) { // a marker file: this one stays where you put it
                snprintf(path, sizeof(path), "%s/mob%d.fur", dir, saved);
                if (FILE *m = fopen(path, "w")) fclose(m);
            }
            saveName(dir, saved++, name);
            done.push_back(look);
            names.push_back(name);
        }
    }
    convertBlocks(dir, saved);
    return saved;
}
// keeps the add-on's icon, shrunk to 32x32, for the list of add-ons
static void saveIcon(const char *dir) {
    char path[128];
    snprintf(path, sizeof(path), "%s/icon.bin", dir);
    remove(path);
    int w, h;
    unsigned char *img = iconFile.empty() ? nullptr : readPng(iconFile.data(), iconFile.size(), w, h);
    if (!img) return;
    static unsigned char out[ICON_TEX * ICON_TEX * 4];
    for (int y = 0; y < ICON_TEX; y++)
        for (int x = 0; x < ICON_TEX; x++)
            memcpy(out + (y * ICON_TEX + x) * 4, img + ((size_t)(y * h / ICON_TEX) * w + x * w / ICON_TEX) * 4, 4);
    free(img);
    if (FILE *f = fopen(path, "wb")) {
        fwrite(out, sizeof(out), 1, f);
        fclose(f);
    }
}
// returns how many textures were saved into dir, or -1 if this is not a zip
static int convertAddon(const char *source, const char *dir) {
    static AddonResult r;
    for (int i = 0; i < 9; i++) r.rank[i] = ADDON_NAMES;
    mobFiles.clear();
    mobBytes = 0;
    addonMobs = 0;
    addonPat = false;
    iconFile.clear();
    FILE *zip = fopen(source, "rb");
    if (!zip) return -1;
    bool isZip = scanZip(r, zip, dir, 0);
    fclose(zip);
    if (!isZip) return -1;
    addonMobs = convertMobs(dir);
    std::vector<PackFile>().swap(mobFiles);
    int saved = 0;
    for (int i = 0; i < 9; i++) {
        if (r.rank[i] == ADDON_NAMES) continue;
        char path[128];
        snprintf(path, sizeof(path), "%s/block%d.bin", dir, i);
        if (FILE *f = fopen(path, "wb")) {
            if (fwrite(r.pix[i], 768, 1, f) == 1) saved++;
            fclose(f);
        }
    }
    if (saved || addonMobs || addonPat) saveIcon(dir);
    if (saved || addonMobs || addonPat) // importing a pack again: drop what the new version no longer has
        for (int i = 0; i < 9; i++) {
            char path[128];
            if (r.rank[i] == ADDON_NAMES) { snprintf(path, sizeof(path), "%s/block%d.bin", dir, i); remove(path); }
            if (!addonPat && !i) { snprintf(path, sizeof(path), "%s/pat.bin", dir); remove(path); }
        }
    if ((saved || addonPat) && !addonMobs)
        for (int i = 0; i < PET_TYPES; i++) {
            char path[128];
            snprintf(path, sizeof(path), "%s/mob%d.bin", dir, i);
            remove(path);
        }
    return saved;
}
