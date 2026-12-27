#pragma once
// Reads mobs (shape + skin) out of an add-on and saves them as mods/mob#.bin
// File: "BWM1", vertex count, vertices (x y z u v, in blocks), 64x64 RGBA skin
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

const int PET_TYPES = 16, PET_VERTS = 1024 * 36, PET_TEX = 128; // 1024 boxes, 128x128 skin
struct PetVtx { float x, y, z, u, v; };
struct PackFile { std::string name; std::vector<unsigned char> data; };
struct J { char type = 0; double n = 0; std::string key, s; std::vector<J> kids;
    const J *get(const char *k) const { for (auto &c : kids) if (c.key == k) return &c; return nullptr; }
    double at(size_t i, double d = 0) const { return i < kids.size() ? kids[i].n : d; } };

static void skipSpace(const char *&p, const char *e) {
    while (p < e) {
        if ((unsigned char)*p <= ' ') p++;
        else if (e - p > 1 && p[0] == '/' && p[1] == '/') { while (p < e && *p != '\n') p++; }
        else if (e - p > 1 && p[0] == '/' && p[1] == '*') { p += 2; while (e - p > 1 && !(p[0] == '*' && p[1] == '/')) p++; p = e - p > 1 ? p + 2 : e; }
        else break;
    }
}
static std::string readString(const char *&p, const char *e) {
    std::string s;
    for (p++; p < e && *p != '"'; p++) { if (*p == '\\' && e - p > 1) p++; s += *p; }
    if (p < e) p++;
    return s;
}
static bool readJson(const char *&p, const char *e, J &j, int depth) {
    skipSpace(p, e);
    if (p >= e || depth > 24) return false;
    if (*p == '{' || *p == '[') {
        j.type = *p++;
        char end = j.type == '{' ? '}' : ']';
        while (true) {
            skipSpace(p, e);
            if (p >= e) return false;
            if (*p == end) { p++; return true; }
            if (*p == ',') { p++; continue; }
            J c;
            if (j.type == '{') {
                if (*p != '"') return false;
                c.key = readString(p, e);
                skipSpace(p, e);
                if (p >= e || *p++ != ':') return false;
            }
            if (j.kids.size() > 4000 || !readJson(p, e, c, depth + 1)) return false;
            j.kids.push_back(std::move(c));
        }
    }
    if (*p == '"') { j.type = '"'; j.s = readString(p, e); return true; }
    const char *from = p;
    while (p < e && !strchr(",]} \t\r\n", *p)) p++;
    j.type = 'n';
    j.n = *from == 't' ? 1 : atof(std::string(from, p).c_str());
    return p > from;
}
// turns a point around a pivot, using the add-on's angle directions
static void turn(float *p, const J *pivot, const J *rot) {
    if (!rot) return;
    float c[3] = {0, 0, 0};
    if (pivot) for (int i = 0; i < 3; i++) c[i] = i ? pivot->at(i) : -pivot->at(i);
    for (int i = 0; i < 3; i++) p[i] -= c[i];
    for (int axis = 0; axis < 3; axis++) {
        float a = rot->at(axis) * 0.0174533f, co = cosf(a), si = sinf(a);
        int u = (axis + 1) % 3, v = (axis + 2) % 3;
        float x = p[u], y = p[v];
        if (axis == 2) { p[u] = x * co - y * si; p[v] = x * si + y * co; }
        else { p[u] = x * co + y * si; p[v] = -x * si + y * co; }
    }
    for (int i = 0; i < 3; i++) p[i] += c[i];
}
static void buildShape(const J &geo, float tw, float th, std::vector<PetVtx> &out) {
    const J *bones = geo.get("bones");
    if (!bones || tw <= 0 || th <= 0) return;
    for (auto &bone : bones->kids) {
        const J *cubes = bone.get("cubes");
        if (!cubes) continue;
        for (auto &cube : cubes->kids) {
            const J *o = cube.get("origin"), *s = cube.get("size"), *uv = cube.get("uv"), *inf = cube.get("inflate");
            if (!o || !s || !uv || out.size() + 36 > (size_t)PET_VERTS) continue;
            float w = s->at(0), h = s->at(1), d = s->at(2), g = inf ? inf->n : bone.get("inflate") ? bone.get("inflate")->n : 0;
            float lo[3], hi[3];
            for (int i = 0; i < 3; i++) { lo[i] = o->at(i) - g; hi[i] = o->at(i) + s->at(i) + g; }
            lo[0] = -(o->at(0) + s->at(0)) - g; hi[0] = -o->at(0) + g;
            const J *m = cube.get("mirror") ? cube.get("mirror") : bone.get("mirror");
            bool mirror = m && m->n != 0;
            w = floorf(w + 0.001f); h = floorf(h + 0.001f); d = floorf(d + 0.001f); // the skin uses whole pixels
            // faces: north, south, east, west, up, down. corners go top-left, top-right, bottom-right, bottom-left
            static const char *names[6] = {"north", "south", "east", "west", "up", "down"};
            static const int corner[6][4][3] = {
                {{1,1,0},{0,1,0},{0,0,0},{1,0,0}}, {{0,1,1},{1,1,1},{1,0,1},{0,0,1}}, {{1,1,1},{1,1,0},{1,0,0},{1,0,1}},
                {{0,1,0},{0,1,1},{0,0,1},{0,0,0}}, {{1,1,1},{0,1,1},{0,1,0},{1,1,0}}, {{1,0,1},{0,0,1},{0,0,0},{1,0,0}}};
            float u0 = uv->at(0), v0 = uv->at(1);
            const float box[6][4] = {{u0 + d, v0 + d, w, h}, {u0 + 2 * d + w, v0 + d, w, h}, {u0, v0 + d, d, h},
                                     {u0 + d + w, v0 + d, d, h}, {u0 + d, v0, w, d}, {u0 + d + w, v0, w, d}};
            for (int f = 0; f < 6; f++) {
                int from = mirror && (f == 2 || f == 3) ? 5 - f : f; // mirroring swaps the sides
                float r[4] = {box[from][0], box[from][1], box[from][2], box[from][3]};
                if (uv->type == '{') { // every face listed on its own
                    const J *face = uv->get(names[f]);
                    if (!face || !face->get("uv") || !face->get("uv_size")) continue;
                    r[0] = face->get("uv")->at(0); r[1] = face->get("uv")->at(1);
                    r[2] = face->get("uv_size")->at(0); r[3] = face->get("uv_size")->at(1);
                    if (f >= 4) { r[0] += r[2]; r[1] += r[3]; r[2] = -r[2]; r[3] = -r[3]; } // top and bottom are stored turned around
                }
                PetVtx q[4];
                for (int k = 0; k < 4; k++) {
                    float p[3];
                    for (int i = 0; i < 3; i++) p[i] = corner[f][k][i] ? hi[i] : lo[i];
                    turn(p, cube.get("pivot"), cube.get("rotation"));
                    const J *b = &bone; // then the bone, and the bones it hangs from
                    for (int up = 0; b && up < 8; up++) {
                        turn(p, b->get("pivot"), b->get("bind_pose_rotation"));
                        turn(p, b->get("pivot"), b->get("rotation"));
                        const J *parent = b->get("parent"), *next = nullptr;
                        for (auto &other : bones->kids)
                            if (parent && other.get("name") && other.get("name")->s == parent->s) next = &other;
                        b = next;
                    }
                    bool right = k == 1 || k == 2;
                    if (mirror && uv->type != '{') right = !right;
                    q[k] = {-p[0] / 16, p[1] / 16, -p[2] / 16, // add-on mobs face the other way
                            (r[0] + (right ? r[2] : 0)) / tw, 1 - (r[1] + (k >= 2 ? r[3] : 0)) / th};
                }
                const int order[6] = {0, 1, 2, 0, 2, 3};
                for (int i : order) out.push_back(q[i]);
            }
        }
    }
}
static const PackFile *findFile(const std::vector<PackFile> &files, const std::string &end) {
    for (auto &f : files)
        if (f.name.size() >= end.size() && !f.name.compare(f.name.size() - end.size(), end.size(), end)) return &f;
    return nullptr;
}
static std::string lower(std::string s) { for (char &c : s) c = tolower((unsigned char)c); return s; }
static bool parseFile(const PackFile &f, J &j) {
    const char *p = (const char *)f.data.data(), *e = p + f.data.size();
    if (f.data.size() > 1536 * 1024) return false;
    if (e - p > 3 && (unsigned char)p[0] == 0xEF) p += 3;
    return readJson(p, e, j, 0);
}
// finds the shape with this name, in the new or the old layout
static bool findShape(const std::vector<PackFile> &files, const std::string &id, std::vector<PetVtx> &out) {
    for (auto &f : files) {
        J j;
        if (f.name.find(".json") == std::string::npos || !parseFile(f, j)) continue;
        if (const J *list = j.get("minecraft:geometry"))
            for (auto &g : list->kids) {
                const J *d = g.get("description");
                if (!d || !d->get("identifier") || d->get("identifier")->s != id) continue;
                const J *w = d->get("texture_width"), *h = d->get("texture_height");
                buildShape(g, w ? w->n : 64, h ? h->n : 64, out);
                return !out.empty();
            }
        for (auto &g : j.kids)
            if (g.key == id || !g.key.compare(0, id.size() + 1, id + ":")) {
                const J *w = g.get("texturewidth"), *h = g.get("textureheight");
                buildShape(g, w ? w->n : 64, h ? h->n : 32, out);
                return !out.empty();
            }
    }
    return false;
}
