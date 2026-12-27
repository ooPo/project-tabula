// The IOP's registers that more than one of the core's files, the starter and the pieces
// use. One that a single file uses is defined there, beside what's done with it. Whoever
// includes this has u8 and u32 already.

#pragma once

#define REGISTER(address) (*(volatile u32*)(address))

// The interrupts' lines: what's waiting, what's let through, and the switch for them all
#define I_STAT REGISTER(0xBF801070)
#define I_MASK REGISTER(0xBF801074)
#define I_CTRL REGISTER(0xBF801078)
enum { LINE_CDVD = 1 << 2, LINE_DMA = 1 << 3 };

// The DMA's interrupts, for its first seven channels and for the rest
#define DICR REGISTER(0xBF8010F4)
#define DPCR2 REGISTER(0xBF801570)
#define DICR2 REGISTER(0xBF801574)

// The emulator's form's console port (docs/history/sif-and-iop.md): a console has nothing there
#define CONSOLE (*(volatile u8*)0xBF802023)
