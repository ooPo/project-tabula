// What Sony's IOP does with the DMA controller's library, seen in the emulator: watched,
// not measured (docs/design.md). The module makes the calls a driver makes to set a channel
// up, on channels it then leaves as they were, and says what each returns and what the
// channel's registers and the controller's read after. A transfer is never started on a
// channel with a device behind it. The EE's half, loader.c, loads it.

#include <dmacman.h>
#include <loadcore.h>
#include <stdio.h>

#define R(address) (*(volatile unsigned*)(address))
#define DPCR R(0xBF8010F0)
#define DPCR2 R(0xBF801570)

// A channel's three registers: the first seven lie from 0xBF801080, the rest from 0xBF801500
static volatile unsigned* channel(unsigned number) {
    return (volatile unsigned*)(number < 7 ? 0xBF801080 + number * 16 : 0xBF801500 + (number - 7) * 16);
}

static unsigned char memory[64];

static void say(const char* what, unsigned number, int returned) {
    volatile unsigned* at = channel(number);
    // The module's own memory is wherever the loader put it: said as 0x00AAAAAA
    printf("watch: %s on-%u returned %d: address %08x count %08x control %08x\n", what, number,
           returned, at[0] == ((unsigned)memory & 0x00FFFFFF) ? 0x00AAAAAA : at[0], at[1], at[2]);
}

static unsigned bits(unsigned number) { // The channel's four in the controller's registers
    return number < 7 ? (DPCR >> (number * 4)) & 15 : (DPCR2 >> ((number - 7) * 4)) & 15;
}

int _start(int argc, char* argv[]) {
    static const unsigned tried[] = {5, 8, 12}; // PIO's, the expansion bay's, the pad port's way out
    for (unsigned i = 0; i < sizeof tried / sizeof tried[0]; ++i) {
        const unsigned number = tried[i];
        volatile unsigned* at = channel(number);
        const unsigned kept[3] = {at[0], at[1], at[2]};
        const unsigned kept_bits = bits(number);
        printf("watch: channel-%u's bits before %x\n", number, bits(number));
        sceEnableDMAChannel(number);
        printf("watch: enabled %x\n", bits(number));
        sceSetDMAPriority(number, 5);
        printf("watch: priority-5 %x\n", bits(number));
        sceSetDMAPriority(number, 0x1B);
        printf("watch: priority-0x1b %x\n", bits(number));
        sceDisableDMAChannel(number);
        printf("watch: disabled %x\n", bits(number));
        say("slice-to-memory", number, sceSetSliceDMA(number, (void*)0x00123400, 0x24, 3, 0));
        say("slice-from-memory", number, sceSetSliceDMA(number, (void*)0x00123400, 0x24, 3, 1));
        say("slice-kernel-address", number, sceSetSliceDMA(number, (void*)0x80123400, 4, 1, 0));
        say("slice-of-nothing", number, sceSetSliceDMA(number, memory, 0, 0, 0));
        say("slice-big", number, sceSetSliceDMA(number, memory, 0x12345, 0x12345, 1));
        at[0] = kept[0];
        at[1] = kept[1];
        at[2] = kept[2];
        sceSetDMAPriority(number, kept_bits & 7);
        if (kept_bits & 8) {
            sceEnableDMAChannel(number);
        }
        printf("watch: put-back-as-it-was %d\n", bits(number) == kept_bits);
    }
    say("slice-on-a-channel-there-isn't", 5, sceSetSliceDMA(13, memory, 4, 1, 0));
    // Started with nothing to move, on PIO's channel, which has nothing behind it
    volatile unsigned* pio = channel(5);
    const unsigned control = pio[2];
    sceSetSliceDMA(5, memory, 4, 1, 0);
    sceStartDMA(5);
    printf("watch: started: control %08x\n", pio[2]);
    pio[2] = control;
    return MODULE_RESIDENT_END;
}
