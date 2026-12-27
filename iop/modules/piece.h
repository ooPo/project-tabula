// What a piece of the core that's a module of its own is built with (docs/history/milestone-4.md):
// the same sources as the core's, with this in core.h's place. A piece asks the rest only
// through import tables, as any module does, so it runs under whoever's LOADCORE loads it:
// Tabula's own, a game's, or Sony's in the emulator.

#pragma once

typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef int s32;

#include "../registers.h"

u32 interrupts_off(void);         // Returns Status as it was
void interrupts_back(u32 status); // Puts back what interrupts_off returned
extern int in_interrupt;

void say(const char* text);
void say_hex(u32 value);
