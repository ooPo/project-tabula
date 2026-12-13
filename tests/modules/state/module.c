// What Sony's IOP says of how it was started, seen in the emulator: watched, not measured
// (docs/design.md). The module asks for each of the boot modes, which a module asks to know
// what kind of start this was, and for the system's flag, an event flag of the kernel's own.
// The EE's half, loader.c, loads it.

#include <loadcore.h>
#include <stdio.h>
#include <thbase.h>
#include <thevent.h>

int _start(int argc, char* argv[]) {
    for (int mode = 0; mode <= 8; ++mode) {
        const unsigned* found = (const unsigned*)QueryBootMode(mode);
        if (!found) {
            printf("watch: boot-mode-%d none\n", mode);
            continue;
        }
        const unsigned words = (found[0] >> 24) & 0xFF; // How many words follow, by its own count
        printf("watch: boot-mode-%d %08x", mode, found[0]);
        for (unsigned i = 1; i <= words && i <= 4; ++i) {
            printf(" %08x", found[i]);
        }
        printf("\n");
    }
    const int flag = GetSystemStatusFlag();
    u32 bits = 0xEEEE;
    printf("watch: the system's flag is a number above 0 %d, and the same asked again %d\n", flag > 0,
           flag == GetSystemStatusFlag());
    const int polled = PollEventFlag(flag, 0xFFFFFFFF, WEF_OR, &bits);
    printf("watch: polled-for-any-bit %d with %x\n", polled, (unsigned)bits);
    return MODULE_RESIDENT_END;
}
