#pragma once
// The console's Play Coins (earned by walking, 300 at most), kept in shared extdata 0xf000000b
#include <3ds.h>

// spend = 0 only reads. returns the coins left, or -1 if it failed (nothing is taken then)
static int playCoins(int spend) {
    const u32 where[3] = {MEDIATYPE_NAND, 0xf000000b, 0x00048000};
    FS_Path path = {PATH_BINARY, sizeof(where), where};
    FS_Archive archive;
    if (R_FAILED(FSUSER_OpenArchive(&archive, ARCHIVE_SHARED_EXTDATA, path))) return -1;
    int left = -1;
    Handle file;
    if (R_SUCCEEDED(FSUSER_OpenFile(&file, archive, fsMakePath(PATH_ASCII, "/gamecoin.dat"),
                                    spend ? FS_OPEN_READ | FS_OPEN_WRITE : FS_OPEN_READ, 0))) {
        u8 head[6]; // 4 bytes that mark the file, then the number of coins
        u32 got = 0;
        if (R_SUCCEEDED(FSFILE_Read(file, &got, 0, head, sizeof(head))) && got == sizeof(head) &&
            head[0] == 0x00 && head[1] == 0x4F && head[2] == 0 && head[3] == 0) {
            int have = head[4] | head[5] << 8;
            if (!spend) left = have;
            else if (have >= spend) {
                u16 now = have - spend;
                u32 put = 0;
                if (R_SUCCEEDED(FSFILE_Write(file, &put, 4, &now, sizeof(now), FS_WRITE_FLUSH)) && put == sizeof(now))
                    left = now;
            }
        }
        FSFILE_Close(file);
    }
    FSUSER_CloseArchive(archive);
    return left;
}
