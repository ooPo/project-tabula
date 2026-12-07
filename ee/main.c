// The EE's kernel, from its first C: it maps memory for programs, takes the processor's
// vectors, loads the program the ROM holds, and starts it as the first thread.

#include "kernel.h"

// --- The TLB: what a program's addresses reach.
//
// Programs run in user mode, where every address goes through the TLB. All of main memory is
// given at its own address, the hardware's registers at theirs, uncached, and the scratchpad
// at 0x70000000. What Sony's kernel maps, and what it keeps from a program, hasn't been asked
// of a console (docs/ee-kernel/kernel.md).

static void write_tlb(u32 index, u32 page_mask, u32 entry_hi, u32 entry_lo0, u32 entry_lo1) {
    __asm__ volatile("mtc0 %0, $0\n"
                     "mtc0 %1, $5\n"
                     "mtc0 %2, $10\n"
                     "mtc0 %3, $2\n"
                     "mtc0 %4, $3\n"
                     "sync.p\n"
                     "tlbwi\n"
                     "sync.p"
                     :
                     : "r"(index), "r"(page_mask), "r"(entry_hi), "r"(entry_lo0), "r"(entry_lo1));
}

enum {
    PAGES_4K = 0x00000000, PAGES_64K = 0x0001E000, PAGES_16M = 0x01FFE000,
    CACHED = 3 << 3, UNCACHED = 2 << 3,
    WRITABLE_VALID_GLOBAL = 7,
};
#define FRAME(address) (((address) >> 12) << 6)
#define SCRATCHPAD 0x80000000u

static void set_tlb(void) {
    u32 index = 0;
    const u32 memory = CACHED | WRITABLE_VALID_GLOBAL;
    const u32 registers = UNCACHED | WRITABLE_VALID_GLOBAL;
    write_tlb(index++, PAGES_16M, 0x00000000, FRAME(0x00000000) | memory,
              FRAME(0x01000000) | memory);
    write_tlb(index++, PAGES_64K, 0x10000000, FRAME(0x10000000) | registers,
              FRAME(0x10010000) | registers);
    write_tlb(index++, PAGES_64K, 0x11000000, FRAME(0x11000000) | registers,
              FRAME(0x11010000) | registers);
    write_tlb(index++, PAGES_4K, 0x12000000, FRAME(0x12000000) | registers,
              FRAME(0x12001000) | registers);
    write_tlb(index++, PAGES_4K, 0x70000000, SCRATCHPAD | memory, memory);
    const u32 wired = index;
    for (; index < 48; ++index) { // The rest match nothing a program can ask for
        write_tlb(index, PAGES_4K, 0xE0000000 + index * 0x2000, 0, 0);
    }
    __asm__ volatile("mtc0 %0, $6\nmtc0 $0, $10\nsync.p" : : "r"(wired));
}

// --- The vectors: all five come to the one way in.

static void set_vectors(void) {
    static const u32 vectors[] = {0x80000000, 0x80000080, 0x80000100, 0x80000180, 0x80000200};
    for (u32 i = 0; i < sizeof vectors / sizeof vectors[0]; ++i) {
        u32* at = (u32*)vectors[i];
        for (u32 word = 0; word < 4; ++word) {
            at[word] = vector_stub[word];
        }
    }
    write_status(STATUS_KERNEL); // And the vectors are in memory from here, not in the ROM
}

// --- The ROM's files (tools/mkrom has the format).

struct Entry {
    char name[10];
    u16 extra;
    u32 size;
};

static int same_name(const char* name, const char* wanted) {
    for (u32 i = 0; i < 10; ++i) {
        if (name[i] != wanted[i]) {
            return 0;
        }
        if (wanted[i] == 0) {
            break;
        }
    }
    return 1;
}

static const u8* rom_file(const char* wanted, u32* size) {
    const u8* const rom = (const u8*)0xBFC00000;
    const struct Entry* directory = 0;
    for (u32 at = 0; at < 0x400000 && !directory; at += 16) {
        if (same_name((const char*)rom + at, "RESET")) {
            directory = (const struct Entry*)(rom + at);
        }
    }
    u32 offset = 0;
    for (const struct Entry* entry = directory; entry && entry->name[0] != 0; ++entry) {
        if (same_name(entry->name, wanted)) {
            *size = entry->size;
            return rom + offset;
        }
        offset += (entry->size + 15) & ~15u;
    }
    return 0;
}

// --- Loading a program: an ELF file's parts go where they say, and it says where it starts.

static u32 word_at(const u8* at) {
    return (u32)at[0] | (u32)at[1] << 8 | (u32)at[2] << 16 | (u32)at[3] << 24;
}

static u32 load_program(const u8* file, u32 size) {
    if (size < 52 || word_at(file) != 0x464C457F) {
        stop("PROGRAM isn't an ELF file");
    }
    const u32 headers = word_at(file + 0x1C);
    const u32 header_size = file[0x2A] | (u32)file[0x2B] << 8;
    const u32 count = file[0x2C] | (u32)file[0x2D] << 8;
    for (u32 i = 0; i < count; ++i) {
        const u8* header = file + headers + i * header_size;
        if (word_at(header) != 1) { // Only the parts that are loaded
            continue;
        }
        const u32 offset = word_at(header + 4), address = word_at(header + 8);
        const u32 in_file = word_at(header + 16), in_memory = word_at(header + 20);
        if (address < 0x00080000 || address + in_memory > MEMORY_SIZE || offset + in_file > size) {
            stop("PROGRAM has a part that doesn't fit");
        }
        u8* to = (u8*)(0x80000000 | address);
        for (u32 at = 0; at < in_file; ++at) {
            to[at] = file[offset + at];
        }
        for (u32 at = in_file; at < in_memory; ++at) {
            to[at] = 0;
        }
    }
    return word_at(file + 0x18);
}

void kernel_main(void) {
    say("tabula: the EE's kernel is up\n");
    set_tlb();
    set_vectors();
    set_system_calls();

    u32 size = 0;
    const u8* program = rom_file("PROGRAM", &size);
    if (!program) {
        say("tabula: the ROM has no PROGRAM to run\n");
        for (;;) {
        }
    }
    set_threads(load_program(program, size));
    start_first_thread(&threads[current].context);
}
