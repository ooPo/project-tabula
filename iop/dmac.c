// The DMA controller's library for modules (dmacman): what a driver calls to set one of the
// thirteen channels up and start it, as Sony's was watched to do it (docs/iop/dmacman.md).
// The first seven channels' registers lie from 0xBF801080 and the other six's from
// 0xBF801500, 16 bytes each: address, count, control. Each channel has four bits in one of
// the controller's two registers: its priority in three, and whether it's on.

#include "core.h"

enum {
    CHANNELS = 13,
    ON = 8,
    FROM_MEMORY = 0x00000201, // Control: in slices, and which way
    TO_MEMORY = 0x40000200,
    START = 0x01000000,
};

static volatile u32* channel(u32 number) {
    return (volatile u32*)(number < 7 ? 0xBF801080 + number * 16 : 0xBF801500 + (number - 7) * 16);
}

// The controller's register a channel's four bits are in, and how far up it they lie.
static volatile u32* bits_of(u32 number, u32* shift) {
    *shift = (number < 7 ? number : number - 7) * 4;
    return (volatile u32*)(number < 7 ? 0xBF8010F0 : 0xBF801570);
}

static void change(u32 number, u32 clear, u32 set) {
    if (number >= CHANNELS) {
        return;
    }
    u32 shift;
    volatile u32* at = bits_of(number, &shift);
    const u32 status = interrupts_off();
    *at = (*at & ~(clear << shift)) | (set << shift);
    interrupts_back(status);
}

// A transfer in `count` slices of `size` words, to memory or from it. 1, or 0 for a channel
// there isn't. Only the address's low 24 bits and each number's low 16 are used.
s32 lib_dma_slices(u32 number, u32 address, u32 size, u32 count, s32 from_memory) {
    if (number >= CHANNELS) {
        return 0;
    }
    volatile u32* at = channel(number);
    at[0] = address & 0x00FFFFFF;
    at[1] = (count & 0xFFFF) << 16 | (size & 0xFFFF);
    at[2] = from_memory ? FROM_MEMORY : TO_MEMORY;
    return 1;
}

void lib_dma_start(u32 number) {
    if (number < CHANNELS) {
        channel(number)[2] |= START;
    }
}

void lib_dma_priority(u32 number, u32 priority) { change(number, 7, priority & 7); }
void lib_dma_on(u32 number) { change(number, 0, ON); }
void lib_dma_off(u32 number) { change(number, ON, 0); }
