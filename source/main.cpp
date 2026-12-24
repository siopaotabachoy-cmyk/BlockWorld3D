#include <3ds.h>
#include <cstdio>
#include <sys/stat.h>

int main() {
    gfxInitDefault();
    consoleInit(GFX_TOP, nullptr);
    mkdir("sdmc:/3ds", 0777);
    mkdir("sdmc:/3ds/BlockWorld3D", 0777);
    mkdir("sdmc:/3ds/BlockWorld3D/mods", 0777);
    printf("BlockWorld3D - Part 1 works!\n\nPress START to exit.\n");
    while (aptMainLoop()) {
        hidScanInput();
        if (hidKeysDown() & KEY_START) break;
        gfxFlushBuffers();
        gfxSwapBuffers();
        gspWaitForVBlank();
    }
    gfxExit();
    return 0;
}
