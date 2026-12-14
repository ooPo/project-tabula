// What every piece's C has, included by each after it says its name with PIECE: its lines on
// the emulator's console port, and what happens at a call that isn't written.

#include "piece.h"

#define CONSOLE (*(volatile u8*)0xBF802023) // The emulator's form's port

void say(const char* text) {
    while (*text) {
        CONSOLE = (u8)*text++;
    }
}

void say_hex(u32 value) {
    for (int shift = 28; shift >= 0; shift -= 4) {
        CONSOLE = (u8)"0123456789abcdef"[(value >> shift) & 15];
    }
}

__attribute__((unused)) static void stop(const char* why, u32 first, u32 second) {
    say("tabula: " PIECE " stops: ");
    say(why);
    say(" ");
    say_hex(first);
    say(" ");
    say_hex(second);
    say("\n");
    for (;;) {
    }
}

void not_written(void) {
    stop("a call that isn't written, from", (u32)__builtin_return_address(0), 0);
}

extern const u32 exports[];
s32 register_library(const u32* table); // LOADCORE's: other than 0 when the name is taken
