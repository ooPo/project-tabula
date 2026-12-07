// What the TLB gives back of an entry for the scratchpad: the last entry, which the kernel
// doesn't use, is written with the scratchpad's bit and each of the eight cache fields in
// turn, at an address nothing uses, and read back; then the same without the bit. The entry
// is put back as it was.
//
// It's written in kernel mode with interrupts off. This can stop a console: it's run there
// with a hand near the reset button.

#include "probe.h"

static u32 back[2][8][3]; // With the bit and without: PageMask, EntryLo0, EntryLo1 as read back
static char names[2 * 8 * 3][24];

static void write_entry(u32 mask, u32 hi, u32 lo0, u32 lo1) {
    const u32 index = 47;
    __asm__ volatile("mtc0 %0, $0\nmtc0 %1, $5\nmtc0 %2, $10\nmtc0 %3, $2\nmtc0 %4, $3\n"
                     "sync.p\ntlbwi\nsync.p"
                     :
                     : "r"(index), "r"(mask), "r"(hi), "r"(lo0), "r"(lo1));
}

static void read_entry(u32* mask, u32* hi, u32* lo0, u32* lo1) {
    const u32 index = 47;
    __asm__ volatile("mtc0 %0, $0\nsync.p\ntlbr\nsync.p" : : "r"(index));
    __asm__ volatile("mfc0 %0, $5" : "=r"(*mask));
    __asm__ volatile("mfc0 %0, $10" : "=r"(*hi));
    __asm__ volatile("mfc0 %0, $2" : "=r"(*lo0));
    __asm__ volatile("mfc0 %0, $3" : "=r"(*lo1));
}

static void name(char* to, int with, int field, const char* part) {
    const char* start = with ? "scratchpad-c" : "plain-c";
    while (*start) {
        *to++ = *start++;
    }
    *to++ = (char)('0' + field), *to++ = '-';
    while (*part) {
        *to++ = *part++;
    }
    *to = 0;
}

int main(void) {
    static const char* const parts[3] = {"mask", "lo0", "lo1"};
    u32 kept[4], kept_hi, hi;
    int with, field, part;

    DI();
    ee_kmode_enter();
    __asm__ volatile("mfc0 %0, $10" : "=r"(kept_hi));
    read_entry(&kept[0], &kept[1], &kept[2], &kept[3]);
    for (with = 0; with < 2; ++with) {
        for (field = 0; field < 8; ++field) {
            // Valid, writable, global; the scratchpad's bit is EntryLo0's top one
            const u32 low = ((u32)field << 3) | 7;
            write_entry(0, 0x78000000, (with ? 0x80000000 : 0) | low, low);
            read_entry(&back[with][field][0], &hi, &back[with][field][1], &back[with][field][2]);
        }
    }
    write_entry(kept[0], kept[1], kept[2], kept[3]);
    __asm__ volatile("mtc0 %0, $10\nsync.p" : : "r"(kept_hi));
    ee_kmode_exit();
    EI();

    for (with = 1; with >= 0; --with) {
        for (field = 0; field < 8; ++field) {
            for (part = 0; part < 3; ++part) {
                char* text = names[(with * 8 + field) * 3 + part];
                name(text, with, field, parts[part]);
                note(text, (s32)back[with][field][part]);
            }
        }
    }
    report("tlbwrite");
    for (;;) {
        SleepThread();
    }
    return 0;
}
