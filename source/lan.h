#pragma once
// Local wireless multiplayer for two 3DS (UDS). Include inside namespace bw, after stations.h
namespace bw {
static const u32 LAN_ID = 0x42573344;
static const char LAN_PASS[] = "BlockWorld3D";
static udsBindContext lanBind;
static int lanRole = 0; // 0 off, 1 host, 2 joined
static bool lanHeard = false, lanThere = false;
static float lanPos[4];
static u64 lanSeen = 0, lanSent = 0;
static Block lanBase[W][H][D], lanShadow[W][H][D];
static unsigned char lanBaseOff[W][H][D], lanShadowOff[W][H][D];
struct LanPacket { u8 type, n; u16 pad; float pos[4]; u8 block[200][6]; }; // 1 position, 2 blocks, 3 hello

static void lanStop() {
    if (!lanRole) return;
    if (lanRole == 1) udsDestroyNetwork();
    else udsDisconnectNetwork();
    udsUnbind(&lanBind);
    udsExit();
    lanRole = 0;
}
static bool lanHost(u32 seed) {
    if (R_FAILED(udsInit(0x3000, NULL))) return false;
    udsNetworkStruct net;
    udsGenerateDefaultNetworkStruct(&net, LAN_ID, 0, 2);
    if (R_FAILED(udsCreateNetwork(&net, LAN_PASS, sizeof(LAN_PASS), &lanBind, 1, UDS_DEFAULT_RECVBUFSIZE))) { udsExit(); return false; }
    udsSetApplicationData(&seed, sizeof(seed));
    lanRole = 1;
    return true;
}
static bool lanJoin(u32 *seed) {
    if (R_FAILED(udsInit(0x3000, NULL))) return false;
    static u8 scan[0x4000];
    udsNetworkScanInfo *found = NULL;
    size_t total = 0, got = 0;
    bool ok = R_SUCCEEDED(udsScanBeacons(scan, sizeof(scan), &found, &total, LAN_ID, 0, NULL, false)) && total && found;
    if (ok) ok = R_SUCCEEDED(udsGetNetworkStructApplicationData(&found[0].network, seed, sizeof(*seed), &got)) && got == sizeof(*seed);
    if (ok) ok = R_SUCCEEDED(udsConnectNetwork(&found[0].network, LAN_PASS, sizeof(LAN_PASS), &lanBind, UDS_BROADCAST_NETWORKNODEID, UDSCONTYPE_Client, 1, UDS_DEFAULT_RECVBUFSIZE));
    free(found);
    if (ok) lanRole = 2;
    else udsExit();
    return ok;
}
// call once the world is ready
static void lanStart() {
    memcpy(lanBase, map, sizeof(map));
    memcpy(lanBaseOff, off, sizeof(off));
    memcpy(lanShadow, lanBase, sizeof(lanBase));
    memcpy(lanShadowOff, lanBaseOff, sizeof(lanBaseOff));
    lanHeard = lanThere = false;
    lanSeen = lanSent = 0;
}
static void lanSend(const LanPacket &k, size_t size) {
    udsSendTo(UDS_BROADCAST_NETWORKNODEID, 1, UDS_SENDFLAG_Default, &k, size);
}
// swaps positions and block changes. true = the world changed and must be redrawn
static bool lanTick(const float *p, float yaw) {
    if (!lanRole) return false;
    static LanPacket k;
    bool changed = false;
    const u64 now = osGetTime();
    for (int i = 0; i < 16; i++) {
        size_t size = 0;
        u16 from = 0;
        if (R_FAILED(udsPullPacket(&lanBind, &k, sizeof(k), &size, &from)) || size < 4) break;
        lanHeard = true;
        lanSeen = now;
        if (k.type == 1) { memcpy(lanPos, k.pos, sizeof(lanPos)); lanThere = true; }
        if (k.type == 3 && lanRole == 1) { memcpy(lanShadow, lanBase, sizeof(lanBase)); memcpy(lanShadowOff, lanBaseOff, sizeof(lanBaseOff)); } // send every change again
        if (k.type != 2 || k.n > 200) continue;
        for (int b = 0; b < k.n; b++) {
            const u8 *e = k.block[b];
            if (e[0] >= W || e[1] >= H || e[2] >= D) continue;
            map[e[0]][e[1]][e[2]] = lanShadow[e[0]][e[1]][e[2]] = e[3] | e[5] << 8;
            off[e[0]][e[1]][e[2]] = lanShadowOff[e[0]][e[1]][e[2]] = e[4];
            changed = true;
        }
    }
    if (lanSeen && now - lanSeen > 5000) lanThere = false;
    if (now - lanSent < 100) return changed; // ten times a second
    lanSent = now;
    k.pad = 0;
    k.n = 0;
    if (lanRole == 2 && !lanHeard) { k.type = 3; lanSend(k, 4); }
    k.type = 1;
    memcpy(k.pos, p, 3 * sizeof(float));
    k.pos[3] = yaw;
    lanSend(k, __builtin_offsetof(LanPacket, block));
    k.type = 2;
    for (int x = 0; x < W && k.n < 200; x++)
        for (int y = 0; y < H && k.n < 200; y++) {
            if (!memcmp(map[x][y], lanShadow[x][y], D * sizeof(Block)) && !memcmp(off[x][y], lanShadowOff[x][y], D)) continue;
            for (int z = 0; z < D && k.n < 200; z++) {
                if (map[x][y][z] == lanShadow[x][y][z] && off[x][y][z] == lanShadowOff[x][y][z]) continue;
                u8 *e = k.block[k.n++];
                e[0] = x; e[1] = y; e[2] = z;
                lanShadow[x][y][z] = map[x][y][z];
                e[3] = map[x][y][z] & 255;
                e[5] = map[x][y][z] >> 8;
                e[4] = lanShadowOff[x][y][z] = off[x][y][z];
            }
        }
    if (k.n) lanSend(k, __builtin_offsetof(LanPacket, block) + k.n * 6);
    return changed;
}
}
