#pragma once
// Temporary: writes each step of breaking a block to the SD card, to find a freeze.
// The file is closed after every line, so the last line survives a hang.
#include <cstdio>
static int mineLogFrames = 0; // frames still to report after a block breaks
static void mineLog(const char *step) {
    if (FILE *f = fopen("sdmc:/3ds/BlockWorld3D/mine.log", "a")) {
        fprintf(f, "%s\n", step);
        fclose(f);
    }
}
