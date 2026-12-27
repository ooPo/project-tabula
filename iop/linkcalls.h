// What the two processors say to each other over the link, beyond the card's own
// (modules/cardcalls.h): the flags the IOP raises as it comes up, the commands' numbers and
// the servers' numbers. The IOP's core and pieces go by this, and so do the kernel and
// Tabula's own programs on the EE (eeload/link.h). The layouts are PS2SDK's public ones
// (sifcmd.h, sifrpc-common.h).

#pragma once

// The flags the IOP raises for the EE, SMFLG's bits
enum { LINK_UP = 0x10000, COMMANDS_UP = 0x20000, STARTED = 0x40000 };

// Commands. Whole words, in a list of their own: a list that holds one isn't ints
enum {
    SET_NUMBER = 0x80000001,
    START = 0x80000002,
    RESTART = 0x80000003,  // The EE asks for the IOP to be started again, with an image's name
    CALL_END = 0x80000008,
    BIND = 0x80000009,
    CALL = 0x8000000A,
    FETCH = 0x8000000C,    // Memory is asked for from the other side
};

// Servers a program binds to
enum {
    FILE_SERVICE = 0x80000001,
    HEAP_SERVICE = 0x80000003, // Lends the IOP's memory, and loads a file into it
    LOAD_SERVICE = 0x80000006, // Loads a module, or a program for the EE
    PAD_SERVICE = 0x7AB10001,  // Tabula's own module's, OSDPAD: no number of Sony's
};
