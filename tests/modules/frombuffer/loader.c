// What Sony's IOP does when a program has it load a module from the program's own memory,
// seen in the emulator: watched, not measured (docs/design.md). ps2mcp's loader loads its
// six modules this way (docs/history/iop-handover.md). The calls are PS2SDK's: its library lends
// memory on the IOP, sends the file there, asks the loading service's call 6 and gives the
// memory back. Sony's refuses call 6 until PS2SDK's patch has been made to its module in
// memory, which is made here first, as ps2mcp's loader makes it.

#include <fcntl.h>
#include <iopheap.h>
#include <kernel.h>
#include <loadfile.h>
#include <sbv_patches.h>
#include <sifrpc.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

static unsigned char file[65536] __attribute__((aligned(64)));
static unsigned char other[4096] __attribute__((aligned(64)));

int main(void) {
    printf("watch: loading\n");
    SifInitRpc(0);
    SifLoadFileInit();
    SifInitIopHeap();
    const int fd = open("host:module.irx", O_RDONLY);
    const int size = fd >= 0 ? read(fd, file, sizeof file) : -1;
    close(fd);
    printf("watch: the file was read %d\n", size > 0);

    // What the patch returns isn't compared: on Sony's it's 0, and on Tabula's core, where
    // it finds no module of Sony's to patch and call 6 needs none, -1.
    printf("the patch returns %d\n", sbv_patch_enable_lmb());
    int result = 0x1234;
    int id = SifExecModuleBuffer(file, size, 0, NULL, &result);
    printf("watch: with no arguments: a number above 0: %d, and the start's answer %d\n", id > 0, result);
    result = 0x1234;
    int next = SifExecModuleBuffer(file, size, 9, "stay\0two", &result);
    printf("watch: one that stays: the next number %d, and the start's answer %d\n", next == id + 1, result);
    result = 0x1234;
    id = SifExecModuleBuffer(file, size, 6, "leave", &result);
    printf("watch: one that leaves: the number after %d, and the start's answer %d\n", id == next + 1, result);
    memset(other, 0x55, sizeof other);
    result = 0x1234;
    id = SifExecModuleBuffer(other, sizeof other, 0, NULL, &result);
    printf("watch: memory that isn't a module: returns %d, and the answer %d\n", id, result);
    id = SifLoadModule("host:module.irx", 0, NULL);
    printf("watch: and one from its file after: its number is the one that stayed's and %d\n", id - next);
    printf("watch: all finished\n");
    SleepThread();
    return 0;
}
