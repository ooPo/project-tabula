// What a program's registers hold at its first instruction, before PS2SDK's start-up code or
// anything else has run: the program starts here, keeps all 32, and goes on to PS2SDK's start.
//
// What starts the program differs: ps2mcp's loader on a console, the emulator's own loading
// of a file, and in time Tabula's kernel. So these are answers about the loader as much as
// the kernel, and are printed as they are for a reader to compare.

#include "probe.h"

// Kept in .data, which the start-up code leaves alone; it clears .bss.
u64 at_entry[32] = {1};

void probe_entry(void);
asm(".set push\n.set noreorder\n.set noat\n.text\n.align 3\n"
    ".globl probe_entry\nprobe_entry:\n"
    "lui $26, %hi(at_entry)\n"
    "addiu $26, $26, %lo(at_entry)\n"
    "sd $0, 0($26)\n sd $1, 8($26)\n sd $2, 16($26)\n sd $3, 24($26)\n"
    "sd $4, 32($26)\n sd $5, 40($26)\n sd $6, 48($26)\n sd $7, 56($26)\n"
    "sd $8, 64($26)\n sd $9, 72($26)\n sd $10, 80($26)\n sd $11, 88($26)\n"
    "sd $12, 96($26)\n sd $13, 104($26)\n sd $14, 112($26)\n sd $15, 120($26)\n"
    "sd $16, 128($26)\n sd $17, 136($26)\n sd $18, 144($26)\n sd $19, 152($26)\n"
    "sd $20, 160($26)\n sd $21, 168($26)\n sd $22, 176($26)\n sd $23, 184($26)\n"
    "sd $24, 192($26)\n sd $25, 200($26)\n"
    "sd $27, 216($26)\n sd $28, 224($26)\n sd $29, 232($26)\n sd $30, 240($26)\n"
    "sd $31, 248($26)\n"
    "lui $26, %hi(__start)\n"
    "addiu $26, $26, %lo(__start)\n"
    "jr $26\n"
    "nop\n.set pop\n");

int main(void) {
    static const char* const names[32] = {
        "zero", "at", "v0", "v1", "a0", "a1", "a2", "a3", "t0", "t1", "t2", "t3", "t4", "t5",
        "t6", "t7", "s0", "s1", "s2", "s3", "s4", "s5", "s6", "s7", "t8", "t9", "k0", "k1",
        "gp", "sp", "fp", "ra"};
    int i;
    for (i = 1; i < 32; ++i) {
        if (i == 26) {
            continue; // $k0, which the keeping used
        }
        printf("entry: %s-as-started 0x%08x%08x\n", names[i], (unsigned)(at_entry[i] >> 32),
               (unsigned)at_entry[i]);
    }
    printf("entry: finished, 30 answers\n");
    (void)note;
    (void)report;
    for (;;) {
        SleepThread();
    }
    return 0;
}
