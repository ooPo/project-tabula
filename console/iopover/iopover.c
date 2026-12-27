// The IOP's hand-over (docs/history/iop-handover.md): a module that another IOP's kernel loads, and
// that puts Tabula's core in that kernel's place. It carries an image of Tabula's files, the
// core among them (tools/mkrom). With interrupts off it stops every DMA channel, copies
// the image to the top of memory, leaves the core a note of it (iop/handed.h), copies the
// core to its place and enters it. To the EE it's as if the IOP had restarted.
//
// FLAG is the bits of the link's flags the core is to raise when it's up, 0 for none.
// EMULATOR says there's an emulator's console port for the core to print to.

#include <stdio.h>

#include "../../iop/again.h"
#include "../../iop/handed.h"

extern const unsigned char carried[], carried_end[]; // carried.S
extern char _ftext[], _end[];                        // The module's own first and last
void run_on(void* stack_top, void (*function)(void)); // Interrupts off, and another stack
void sled(void);

#define REGISTER(address) (*(volatile unsigned*)(address))
enum { SMCOM = 0xBD000010, I_MASK = 0xBF801074, CORE = 0x80001000, CORES_END = 0x80020000, TOP = 0x801F0000, RUNNING = 1 << 24 };

// Each DMA channel's control register
static const unsigned channels[] = {0xBF801088, 0xBF801098, 0xBF8010A8, 0xBF8010B8, 0xBF8010C8,
                                    0xBF8010D8, 0xBF8010E8, 0xBF801508, 0xBF801518, 0xBF801528,
                                    0xBF801538, 0xBF801548, 0xBF801558};
enum { CHANNELS = sizeof channels / sizeof channels[0], LINK_IN = 10 };

static unsigned stack[1024];
static unsigned at, size, commands;

static unsigned plain(const void* address) { return (unsigned)address & 0x1FFFFFFF; }

static void copy(unsigned to, unsigned from, unsigned bytes) {
    unsigned i;
    for (i = 0; i < bytes; i += 4) {
        *(unsigned*)(to + i) = *(const unsigned*)(from + i);
    }
}

// The image's directory is an entry of 16 bytes for each file, a name in ten and a size in
// the last four, and the files lie in its order from the image's start, each on the next 16.
static unsigned core_in(unsigned image, unsigned* bytes) {
    const unsigned* entry = (const unsigned*)image; // The directory is the image's first file here
    unsigned offset = 0;
    for (; entry[0]; entry += 4) {
        if (entry[0] == 0x43504F49 && (entry[1] & 0x00FFFFFF) == 0x0045524F) { // "IOPCORE"
            *bytes = entry[3];
            return image + offset;
        }
        offset += (entry[3] + 15) & ~15u;
    }
    return 0;
}

static void over(void) {
    unsigned i, waited, core, core_size = 0;

    REGISTER(I_MASK) = 0;
    // A channel that's moving something is given a while to end, but for the link's way in,
    // which always waits for the EE's next
    for (i = 0; i < CHANNELS; ++i) {
        for (waited = 0; i != LINK_IN && (REGISTER(channels[i]) & RUNNING) && waited < 1000000; ++waited) {
        }
        REGISTER(channels[i]) = 0;
    }
    copy(at, (unsigned)carried, size);
    HANDED->magic = WAS_HANDED;
    HANDED->at = at;
    HANDED->size = size;
    HANDED->flag = FLAG;
    HANDED->console = EMULATOR;
    HANDED->commands = commands;
    AGAIN->magic = 0;
    *(unsigned*)NOTE_AT = 0; // The core's own two, of a restart's image and of a game's list (iop/boot.c)
    *(unsigned*)FOR_A_GAME_AT = 0;
    core = core_in(at, &core_size);
    copy(CORE, core, (core_size + 3) & ~3u);
    // No instruction of the old kernel's is to be found in the cache where the core's now
    // are: a run through more instructions than the cache holds leaves it holding those
    sled();
    ((void (*)(void))CORE)();
}

int _start(int argc, char* argv[]) {
    unsigned unused = 0;
    size = ((unsigned)(carried_end - carried) + 3) & ~3u;
    at = (TOP - size) & ~0xFFFu;
    if (plain(_ftext) < plain((void*)CORES_END) || plain(_end) > plain((void*)at)) {
        printf("iopover: this module lies where the core or its image goes, %08x to %08x: nothing done\n",
               (unsigned)_ftext, (unsigned)_end);
        return 1;
    }
    // Where this IOP takes the EE's commands, which the core has to go on doing at first
    commands = REGISTER(SMCOM) & 0x00FFFFFF;
    if (commands != COMMANDS_KEPT && (commands < plain((void*)CORES_END) || commands + 256 > plain((void*)at))) {
        printf("iopover: commands are taken at %08x, where the core or its image goes: nothing done\n", commands);
        return 1;
    }
    if (EMULATOR) {
        printf("iopover: commands are taken at %08x, the module is at %08x to %08x, the image goes to %08x\n", commands,
               (unsigned)_ftext, (unsigned)_end, at);
    }
    if (!core_in((unsigned)carried, &unused)) {
        printf("iopover: the image it carries has no core: nothing done\n");
        return 1;
    }
    run_on(&stack[sizeof stack / sizeof stack[0] - 4], over);
    return 1;
}
