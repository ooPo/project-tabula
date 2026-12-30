// The EE's kernel, from its first C: it maps memory for programs, takes the processor's
// vectors, loads the program the ROM holds, and starts it as the first thread.

#include "kernel.h"

// --- The TLB: what a program's addresses reach.
//
// Programs run in user mode, where every address goes through the TLB, so the TLB's entries
// are the map of what a program has. These are the entries a console's kernel had, read from
// it by probes/tlb.c (tests/results/tlb.txt), each as PageMask, EntryHi, EntryLo0, EntryLo1:
//
//   0       the scratchpad, at 0x70000000
//   1       two pages at the top of the address space for the kernel's own use, which this
//           kernel doesn't use
//   2-9     the registers at 0x10000000, in 4 KB pages
//   10-12   the VUs' memory at 0x11000000, the GS at 0x12000000, the ROMs at 0x1E000000
//   13-21   memory from 0x00080000 to 32 MB, at its own address
//   22-30   the same again at 0x20080000, uncached
//   31-38   and from 0x30100000, uncached and write-combined
//   39-47   nothing
//
// Entry 11 is the one that isn't the record's: under ps2mcp the GS's first 4 KB reads as not
// valid, which is ps2mcp's doing. The kernel's own has the GS's first 64 KB valid
// (docs/ee-kernel/gs-page.md).
//
// Nothing is mapped under 0x00080000, where the kernel is: a program that reads there gets
// an exception.

static const u32 tlb[48][4] = {
    {0x00000000, 0x70000000, 0x8000001F, 0x0000001F},
    {0x00006000, 0xFFFF8000, 0x00001E1F, 0x00001F1F},
    {0x00000000, 0x10000000, 0x00400017, 0x00400053},
    {0x00000000, 0x10002000, 0x00400097, 0x004000D7},
    {0x00000000, 0x10004000, 0x00400117, 0x00400157},
    {0x00000000, 0x10006000, 0x00400197, 0x004001D7},
    {0x00000000, 0x10008000, 0x00400217, 0x00400257},
    {0x00000000, 0x1000A000, 0x00400297, 0x004002D7},
    {0x00000000, 0x1000C000, 0x00400313, 0x00400357},
    {0x00000000, 0x1000E000, 0x00400397, 0x004003D7},
    {0x0001E000, 0x11000000, 0x00440017, 0x00440415},
    {0x0001E000, 0x12000000, 0x00480017, 0x00480415},
    {0x01FFE000, 0x1E000000, 0x00780017, 0x007C0017},
    {0x0007E000, 0x00080000, 0x0000201F, 0x0000301F},
    {0x0007E000, 0x00100000, 0x0000401F, 0x0000501F},
    {0x0007E000, 0x00180000, 0x0000601F, 0x0000701F},
    {0x001FE000, 0x00200000, 0x0000801F, 0x0000C01F},
    {0x001FE000, 0x00400000, 0x0001001F, 0x0001401F},
    {0x001FE000, 0x00600000, 0x0001801F, 0x0001C01F},
    {0x007FE000, 0x00800000, 0x0002001F, 0x0003001F},
    {0x007FE000, 0x01000000, 0x0004001F, 0x0005001F},
    {0x007FE000, 0x01800000, 0x0006001F, 0x0007001F},
    {0x0007E000, 0x20080000, 0x00002017, 0x00003017},
    {0x0007E000, 0x20100000, 0x00004017, 0x00005017},
    {0x0007E000, 0x20180000, 0x00006017, 0x00007017},
    {0x001FE000, 0x20200000, 0x00008017, 0x0000C017},
    {0x001FE000, 0x20400000, 0x00010017, 0x00014017},
    {0x001FE000, 0x20600000, 0x00018017, 0x0001C017},
    {0x007FE000, 0x20800000, 0x00020017, 0x00030017},
    {0x007FE000, 0x21000000, 0x00040017, 0x00050017},
    {0x007FE000, 0x21800000, 0x00060017, 0x00070017},
    {0x0007E000, 0x30100000, 0x0000403F, 0x0000503F},
    {0x0007E000, 0x30180000, 0x0000603F, 0x0000703F},
    {0x001FE000, 0x30200000, 0x0000803F, 0x0000C03F},
    {0x001FE000, 0x30400000, 0x0001003F, 0x0001403F},
    {0x001FE000, 0x30600000, 0x0001803F, 0x0001C03F},
    {0x007FE000, 0x30800000, 0x0002003F, 0x0003003F},
    {0x007FE000, 0x31000000, 0x0004003F, 0x0005003F},
    {0x007FE000, 0x31800000, 0x0006003F, 0x0007003F},
    {0x00000000, 0xE004E000, 0x00000010, 0x00000010},
    {0x00000000, 0xE0050000, 0x00000010, 0x00000010},
    {0x00000000, 0xE0052000, 0x00000010, 0x00000010},
    {0x00000000, 0xE0054000, 0x00000010, 0x00000010},
    {0x00000000, 0xE0056000, 0x00000010, 0x00000010},
    {0x00000000, 0xE0058000, 0x00000010, 0x00000010},
    {0x00000000, 0xE005A000, 0x00000010, 0x00000010},
    {0x00000000, 0xE005C000, 0x00000010, 0x00000010},
    {0x00000000, 0xE005E000, 0x00000010, 0x00000010},
};

static void set_tlb(void) {
    for (u32 index = 0; index < 48; ++index) {
        __asm__ volatile("mtc0 %0, $0\n"
                         "mtc0 %1, $5\n"
                         "mtc0 %2, $10\n"
                         "mtc0 %3, $2\n"
                         "mtc0 %4, $3\n"
                         "sync.p\n"
                         "tlbwi\n"
                         "sync.p"
                         :
                         : "r"(index), "r"(tlb[index][0]), "r"(tlb[index][1]), "r"(tlb[index][2]),
                           "r"(tlb[index][3]));
    }
    const u32 wired = 31; // As a console's kernel has it
    __asm__ volatile("mtc0 %0, $6\nmtc0 $0, $10\nsync.p" : : "r"(wired));
}

// --- What user mode reaches of the kernel's (kernel.h): a handler's way back, system call -5,
// and a thread's function's, which ends the thread as ExitThread does.

void set_shared(void) {
    static const u32 code[8] = {
        0x2403FFFB, 0x0000000C, 0, 0, // addiu $v1, $zero, -5; syscall
        0x24030023, 0x0000000C, 0, 0, // addiu $v1, $zero, 0x23; syscall
    };
    u32* to = (u32*)(0x80000000 | SHARED_HANDLER_DONE);
    for (u32 i = 0; i < 8; ++i) {
        to[i] = code[i];
    }
}

// What the kernel writes as instructions, the vectors, the code it shares and a program of
// the ROM's, is in memory when this returns and nowhere staler: a console's caches hold what
// was there before. An emulator's hold nothing.
void renew_caches(void) {
    AROUND_THE_CACHE(renew_data_cache)();
    AROUND_THE_CACHE(renew_instruction_cache)();
}

// --- The vectors: all five come to the one way in.

static void set_vectors(void) {
    static const u32 vectors[] = {0x80000000, 0x80000080, 0x80000100, 0x80000180, 0x80000200};
    for (u32 i = 0; i < sizeof vectors / sizeof vectors[0]; ++i) {
        u32* at = (u32*)vectors[i];
        for (u32 word = 0; word < 6; ++word) {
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

// Where the files are: the ROM, or the kernel's own memory when it was handed them.
static const u8* rom = (const u8*)0xBFC00000;
static u32 rom_size = 0x400000;

static const u8* rom_file(const char* wanted, u32* size) {
    const struct Entry* directory = 0;
    for (u32 at = 0; at < rom_size && !directory; at += 16) {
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
        stop("a program of the ROM's isn't an ELF file");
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
        if (address < USER_MEMORY || address + in_memory > MEMORY_SIZE || offset + in_file > size) {
            stop("a program of the ROM's has a part that doesn't fit");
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

// Puts a program of the ROM's in memory. Where it starts, or 0 when the ROM hasn't got it.
u32 load_from_rom(const char* name) {
    u32 size = 0;
    const u8* program = rom_file(name, &size);
    const u32 entry = program ? load_program(program, size) : 0;
    renew_caches();
    return entry;
}


// At the reset `given` is nothing. On a console it's what TABULA.ELF hands over
// (handover.h): the kernel was copied into place over another, memory and the caches are fit
// to use already, the IOP is running and stays as it is, and the first program is in memory.
void kernel_main(const struct Handover* given) {
    static struct Handover handed;
    if (given && given->magic == HANDOVER) {
        handed = *given; // It's kept before anything is touched: it lies in a program's memory
    }
    say("tabula: the EE's kernel is up\n");
    if (handed.magic == HANDOVER) {
        say("tabula: handed over with Status ");
        say_hex(handed.status);
        say("\n");
    }
    set_tlb();
    set_vectors();
    set_shared();
    renew_caches();
    if (handed.colours) { // Yellow: the vectors are Tabula's (console/takeover.c has the rest)
        GS_BGCOLOR = 0x00FFFF;
    }
    set_system_calls();

    // The start state, as ExecPS2 makes it again for each program after (thread.c): no
    // handlers and no alarms, the link's flag up, the hardware as a program finds it, and
    // then the interrupts' masks, which are turned over by writing and so go last
    reset_handlers();
    reset_sif();
    set_hardware();
    set_masks();

    if (handed.magic == HANDOVER) {
        rom = (const u8*)handed.files;
        rom_size = handed.files_size;
        keep_numbers(handed.numbers);
        keep_video_output(handed.video_output);
        keep_settings(handed.settings, handed.more_settings);
        set_threads(handed.entry, handed.gp, handed.name);
        set_watch(handed.watch, handed.reboot, handed.watch_pretend, handed.entry, handed.gp, handed.name);
        reset_alarms(); // The watch's first look is aimed
        if (handed.colours) { // Black, and from here console.c's colours say how far it gets
            GS_BGCOLOR = 0;
            colours = 1;
            for (u32 i = 0; i < SYSTEM_CALLS && !(handed.colours & 2); ++i) { // Every call the long way, where it's traced
                fast_calls[i] = 0;
            }
            // And the kernel's own thread plays the trace out when no other can run
            static u8 stack[0x1000] __attribute__((aligned(16)));
            threads[0].context.epc = (u32)trace_idle;
            threads[0].context.gpr[29].lo = (u32)stack + sizeof stack - 64;
        }
    } else {
        const u32 entry = load_from_rom("OSDSYS");
        if (!entry) {
            say("tabula: the ROM has no OSDSYS to run\n");
            for (;;) {
            }
        }
        set_threads(entry, 0, "rom0:OSDSYS");
    }
    start_first_thread(&threads[current].context);
}
