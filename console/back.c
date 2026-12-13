// BACK.ELF: sends a console back to the ROM's own start, Sony's kernel again, without its
// button (docs/console.md). Run by ps2mcp as any program, under Tabula's kernel or Sony's.
//
// A real reset starts both processors. This does the two halves a program can: the IOP is
// asked to start again, with the words Sony's own loader was watched to send
// (docs/ee-kernel/loadexec.md), and when it says it has, the program makes itself a system
// call to get into kernel mode, as TABULA.ELF does, and there jumps to the reset vector
// with the processor's Status as a reset leaves it (back.S). With only the second half the
// ROM's start was watched, in the emulator, to wait for ever on an IOP that had gone on as
// it was.

typedef unsigned int u32;
typedef int s32;

enum {
    K_SifSetDma = 0x77, K_SifSetReg = 0x79, K_SifGetReg = 0x7A, K_SifDmaStat = 0x76,
    IOP_BUFFER = 2, IOP_FLAGS = 4,
    LINK_UP = 0x10000, COMMANDS_UP = 0x20000, STARTED = 0x40000,
    RESET = 0x80000003, INTERRUPT_AND_END = 0x44,
};

struct Transfer {
    u32 from, to;
    s32 size;
    u32 attributes;
};

static s32 sys(s32 number, u32 a, u32 b) {
    register s32 v1 __asm__("$3") = number;
    register u32 a0 __asm__("$4") = a;
    register u32 a1 __asm__("$5") = b;
    register s32 v0 __asm__("$2");
    __asm__ volatile("syscall" : "=r"(v0) : "r"(v1), "r"(a0), "r"(a1) : "memory");
    return v0;
}

static u32 out[32] __attribute__((aligned(64)));

void restart_iop(void) {
    static const char how[] = "rom0:UDNL rom0:EELOADCNF";
    u32* packet = (u32*)((u32)out | 0x20000000); // Around the cache: the channel reads memory
    for (u32 i = 0; i < 32; ++i) {
        packet[i] = 0;
    }
    packet[0] = 16 + 22 * 4;
    packet[2] = RESET;
    packet[4] = sizeof how;
    for (u32 i = 0; i < sizeof how; ++i) {
        ((char*)&packet[6])[i] = how[i];
    }
    struct Transfer transfer = {(u32)out, (u32)sys(K_SifGetReg, IOP_BUFFER, 0), 16 + 22 * 4,
                                INTERRUPT_AND_END};
    sys(K_SifSetReg, IOP_FLAGS, LINK_UP | COMMANDS_UP | STARTED);
    s32 sent;
    do {
        sent = sys(K_SifSetDma, (u32)&transfer, 1);
    } while (sent == 0);
    while (sys(K_SifDmaStat, (u32)sent, 0) >= 0) {
    }
#ifndef DONT_WAIT
    while (!(sys(K_SifGetReg, IOP_FLAGS, 0) & STARTED)) {
    }
#endif
}
