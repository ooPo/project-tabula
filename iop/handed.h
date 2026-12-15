// The note the hand-over's module leaves the core when it has put it in memory in place of
// another IOP's kernel, on a console or under another BIOS in the emulator
// (docs/history/iop-handover.md, console/iopover.c). It's kept across the core's own restarts. With
// it the reset's address isn't the core's: its files are in an image carried at the top of
// memory, and a restart copies the core in afresh from there.

#pragma once

struct Handed {
    unsigned magic;
    unsigned at, size; // The carried image, which what the core lends ends under
    unsigned flag;     // Bits of the link's flags to raise once the first start is through
    unsigned console;  // Whether there's an emulator's console port to print to
    // Where the IOP before took the EE's commands. The EE goes on sending them there until
    // it asks the link again, which a program does after a restart: so the core takes them
    // there until its first restart, and puts 0 here then.
    unsigned commands;
};
#define HANDED ((struct Handed*)0x8001FEC0)
enum { WAS_HANDED = 0x444E4148 };

// A command of Tabula's own, which its kernel sends before a reboot (ee/sif.c): the next
// restart gives the IOP back to whatever the reset's address holds, and isn't the core's
// own again. An IOP of Sony's was watched to pass the number over (tests/modules/sifcmd).
enum { GIVE_BACK = 0x8000001E };

// Where the core itself takes commands: where Sony's BIOS 1.10 and 1.60 do (core.ld)
#define COMMANDS_KEPT 0x00019600

// Where the core puts the few instructions that copy it in afresh (start.S, again_copy)
#define AGAIN_CODE 0x8001FE00
