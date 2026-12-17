// Made-up saves for the pictures of Tabula's screens in the documentation: three folders
// on the card in the first slot, each with an icon.sys that holds a title and nothing
// else, and a file of data. scripts/screens-pictures runs it in Project Emotion's emulator
// on Tabula's image, so the pictures show no title of anyone else's. The names and titles
// are invented. Never for a console's card.

#include <kernel.h>
#include <libmc.h>
#include <loadfile.h>
#include <sifrpc.h>
#include <stdio.h>
#include <string.h>

// The card library's own numbers for a file's opening, which aren't the C library's
enum { WRITE = 2, CREATE = 0x200 };
// icon.sys, as docs/osdsys-screens.md has it: 964 bytes, the title at 0xC0 and where its
// second line starts at 6
enum { ICON = 964, TITLE_AT = 0xC0, BREAK_AT = 6 };

static unsigned char data[70000] __attribute__((aligned(64)));

static int done(void) {
    int result = -99;
    mcSync(0, NULL, &result);
    return result;
}

static void file(const char* path, int size) {
    mcOpen(0, 0, path, WRITE | CREATE);
    const int opened = done();
    mcWrite(opened, data, size);
    const int wrote = done();
    mcClose(opened);
    done();
    printf("saves: %s: %d of %d bytes\n", path, wrote, size);
}

static void save(const char* folder, const char* title, int second_line, int size) {
    char path[64];
    snprintf(path, sizeof path, "/%s", folder);
    mcMkDir(0, 0, path);
    done();
    memset(data, 0, ICON);
    memcpy(data, "PS2D", 4);
    data[BREAK_AT] = second_line;
    strcpy((char*)data + TITLE_AT, title);
    snprintf(path, sizeof path, "/%s/icon.sys", folder);
    file(path, ICON);
    for (int i = 0; i < size; ++i) {
        data[i] = i * 7;
    }
    snprintf(path, sizeof path, "/%s/%s", folder, folder);
    file(path, size);
}

int main(void) {
    SifInitRpc(0);
    SifLoadFileInit();
    SifLoadModule("rom0:SIO2MAN", 0, NULL);
    SifLoadModule("rom0:MCMAN", 0, NULL);
    SifLoadModule("rom0:MCSERV", 0, NULL);
    mcInit(MC_TYPE_MC);
    int type, free, format;
    mcGetInfo(0, 0, &type, &free, &format);
    done();
    save("TABULA-00001GARDEN", "A Garden in Winter", 0, 41000);
    save("TABULA-00002LIGHTHOUSE", "The Lighthouse Keeper's Almanac", 15, 9000);
    save("TABULA-00003PAPER", "Paper Boats", 0, 66000);
    printf("saves: all finished\n");
    return 0;
}
