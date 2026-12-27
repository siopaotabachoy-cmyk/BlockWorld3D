#pragma once
// Downloads an add-on from a link and turns its textures into mods
#include <3ds.h>
#include <citro2d.h>
#include <curl/curl.h>
#include <malloc.h>
#include <dirent.h>
#include <sys/stat.h>
#include <unistd.h>
#include "addon.h"
#include "packs.h"

extern "C" { u32 __stacksize__ = 0x20000; } // secure connections need a bigger stack
extern "C" const u8 cacert_pem[];         // trusted certificates, added by the Makefile
extern "C" const u32 cacert_pem_size;

#define CACERT_FILE "sdmc:/3ds/BlockWorld3D/cacert.pem"
const size_t MAX_ADDON = 512 * 1024 * 1024;
#define DOWNLOAD_FILE "sdmc:/3ds/BlockWorld3D/download.tmp"
struct Download { FILE *file; size_t len; };

// saves straight to the SD card, so big files don't fill the memory
static size_t takeData(char *in, size_t size, size_t n, void *user) {
    Download *d = (Download *)user;
    size_t add = size * n;
    if (add > MAX_ADDON - d->len || fwrite(in, 1, add, d->file) != add) return 0; // too big, or the card is full
    d->len += add;
    return add;
}
static int cancelCheck(void *, curl_off_t, curl_off_t, curl_off_t, curl_off_t) {
    hidScanInput();
    return (hidKeysDown() & KEY_B) || !aptMainLoop(); // non-zero stops the download
}
// converts an add-on into its own folder, so worlds can pick it
static int convertPack(const char *source, const std::string &name, bool jar) {
    std::string dir = std::string(PACKS_DIR) + "/" + name;
    mkdir(PACKS_DIR, 0777);
    bool isNew = mkdir(dir.c_str(), 0777) == 0;
    int n = convertAddon(source, dir.c_str());
    if (n > 0 || addonMobs || addonPat) { // remember Java mods, so My Add-ons can list them apart
        std::string mark = dir + "/java.txt";
        if (!jar) remove(mark.c_str());
        else if (FILE *f = fopen(mark.c_str(), "w")) fclose(f);
    }
    if (isNew && n <= 0 && !addonMobs && !addonPat) rmdir(dir.c_str());
    return n;
}
// asks for a link, downloads it and converts it. returns a message for the screen
static const char *downloadAddon(C3D_RenderTarget *top) {
    static char msg[96];
    char url[512] = "";
    SwkbdState kb;
    swkbdInit(&kb, SWKBD_TYPE_NORMAL, 2, sizeof(url) - 1);
    swkbdSetHintText(&kb, "Link to a .mcpack, .mcaddon or .jar file");
    if (swkbdInputText(&kb, url, sizeof(url)) != SWKBD_BUTTON_RIGHT || !url[0]) return "Cancelled";

    C2D_TextBuf tb = C2D_TextBufNew(64);
    C2D_Text t;
    C2D_TextParse(&t, tb, "Downloading... hold B to cancel");
    C3D_FrameBegin(C3D_FRAME_SYNCDRAW);
    C2D_TargetClear(top, C2D_Color32(45, 45, 60, 255));
    C2D_SceneBegin(top);
    C2D_DrawText(&t, C2D_WithColor, 70, 105, 0, 0.6f, 0.6f, C2D_Color32(255, 255, 255, 255));
    C3D_FrameEnd(0);
    C2D_TextBufDelete(tb);

    if (FILE *f = fopen(CACERT_FILE, "wb")) {
        fwrite(cacert_pem, 1, cacert_pem_size, f);
        fclose(f);
    }
    u32 *soc = (u32 *)memalign(0x1000, 0x100000);
    if (!soc) return "Not enough memory";
    if (R_FAILED(socInit(soc, 0x100000))) { free(soc); return "Could not start the internet"; }

    Download d = {fopen(DOWNLOAD_FILE, "wb"), 0};
    if (!d.file) { socExit(); free(soc); return "Could not write to the SD card"; }
    CURLcode res = CURLE_FAILED_INIT;
    curl_global_init(CURL_GLOBAL_DEFAULT);
    if (CURL *c = curl_easy_init()) {
        curl_easy_setopt(c, CURLOPT_URL, url);
        curl_easy_setopt(c, CURLOPT_USERAGENT, "BlockWorld3D");
        curl_easy_setopt(c, CURLOPT_FOLLOWLOCATION, 1L);
        curl_easy_setopt(c, CURLOPT_FAILONERROR, 1L);
        curl_easy_setopt(c, CURLOPT_CAINFO, CACERT_FILE);
        curl_easy_setopt(c, CURLOPT_CONNECTTIMEOUT, 20L);
        curl_easy_setopt(c, CURLOPT_LOW_SPEED_LIMIT, 1L);
        curl_easy_setopt(c, CURLOPT_LOW_SPEED_TIME, 30L);
        curl_easy_setopt(c, CURLOPT_WRITEFUNCTION, takeData);
        curl_easy_setopt(c, CURLOPT_WRITEDATA, &d);
        curl_easy_setopt(c, CURLOPT_NOPROGRESS, 0L);
        curl_easy_setopt(c, CURLOPT_XFERINFOFUNCTION, cancelCheck);
        res = curl_easy_perform(c);
        curl_easy_cleanup(c);
    }
    curl_global_cleanup();
    socExit();
    free(soc);
    if (fclose(d.file) && res == CURLE_OK) res = CURLE_WRITE_ERROR;

    if (res != CURLE_OK) snprintf(msg, sizeof(msg), "Failed: %s", curl_easy_strerror(res));
    else {
        int n = convertPack(DOWNLOAD_FILE, packName(url), lower(url).find(".jar") != std::string::npos);
        if (n < 0) strcpy(msg, "Not an add-on file. Is it a web page?");
        else if (addonPat) strcpy(msg, "Added patting! Pick it in a new world");
        else if (!n && !addonMobs) strcpy(msg, "Nothing in it that this game can use");
        else snprintf(msg, sizeof(msg), "Added %d textures, %d mobs!", n, addonMobs);
    }
    remove(DOWNLOAD_FILE);
    return msg;
}

#define IMPORT_DIR "sdmc:/3ds/BlockWorld3D/import"
// converts an add-on file from the SD card. each call takes the next file in the folder
static const char *importAddon() {
    static char msg[96];
    static int next = 0;
    std::vector<std::string> found;
    if (DIR *dir = opendir(IMPORT_DIR)) {
        while (dirent *e = readdir(dir)) {
            const char *ext = strrchr(e->d_name, '.');
            if (ext && (!strcasecmp(ext, ".mcaddon") || !strcasecmp(ext, ".mcpack") || !strcasecmp(ext, ".zip") || !strcasecmp(ext, ".jar")))
                found.push_back(e->d_name);
        }
        closedir(dir);
    }
    if (found.empty()) return "Put add-ons in BlockWorld3D/import";
    std::string path = std::string(IMPORT_DIR) + "/" + found[next++ % found.size()];
    struct stat info;
    if (stat(path.c_str(), &info)) return "Could not open the file";
    if ((size_t)info.st_size > MAX_ADDON) return "File is over 512 MB";
    int n = convertPack(path.c_str(), packName(path), lower(path).find(".jar") != std::string::npos);
    if (n < 0) return "Not an add-on file";
    if (addonPat) return "Added patting! Pick it in a new world";
    if (!n && !addonMobs) return "Nothing in it that this game can use";
    snprintf(msg, sizeof(msg), "Added %d textures, %d mobs!", n, addonMobs);
    return msg;
}
