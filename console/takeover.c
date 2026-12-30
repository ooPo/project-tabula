// TABULA.ELF: the program that puts Tabula's kernel in place of Sony's on a console, where
// the kernel is a copy in memory (docs/console.md). It carries the image's files. Started as
// any program, it reads what the new kernel is to be told while Sony's still answers, enters
// kernel mode (start.S), and then, with interrupts off and nothing else running: waits for
// the link to the IOP to be idle, puts the first program in memory if it carries one, copies
// the image's files to just past where the kernel will end, copies the kernel to where it
// runs, renews the caches and enters it. The IOP isn't touched.
//
// The first program is the one carried, or else what's already in memory at FIRST_ENTRY,
// which is how ps2mcp's loader is started again.

#include "../ee/handover.h"

typedef unsigned char u8;
typedef unsigned short u16;

extern const u8 image[], image_end[], first[], first_end[];
void enter(u32 where, const struct Handover* given) __attribute__((noreturn));

#ifndef FIRST_ENTRY
#define FIRST_ENTRY 0
#endif
#ifndef FIRST_GP
#define FIRST_GP 0
#endif
#ifndef FIRST_NAME
#define FIRST_NAME "host:first.elf"
#endif

#define REGISTER(address) (*(volatile u32*)(address))
#define D6_CHCR REGISTER(0xB000C400)
#define GS_PMODE (*(volatile unsigned long*)0xB2000000)
#define GS_BGCOLOR (*(volatile unsigned long*)0xB20000E0)

struct Entry {
    char name[10];
    u16 extra;
    u32 size;
};

struct Loaded { // What the kernel's file begins with (ee/start.S)
    u32 magic, load, entry, memory;
};

static struct Handover handover;

// A stage passed, as a colour filling the screen: the GS's background, with both of its
// pictures off. Only when it's built to (COLOURS): a console that stops shows how far it got.
// In order: blue, in kernel mode; teal, the first program is there; green, the kernel is in
// place; then the kernel's own, yellow with its vectors in (ee/main.c), black as it starts
// the first program, and from there what ee/console.c says. Red is a stop here.
static void stage(u32 colour) {
#ifdef COLOURS
    GS_PMODE = 0;
    GS_BGCOLOR = colour;
#else
    (void)colour;
#endif
}

static s32 sys(s32 number, u32 a) {
    register s32 v1 __asm__("$3") = number;
    register u32 a0 __asm__("$4") = a;
    register s32 v0 __asm__("$2");
    __asm__ volatile("syscall" : "=r"(v0) : "r"(v1), "r"(a0) : "memory");
    return v0;
}

// The settings' calls are Sony's C functions and keep none of the registers a function
// needn't: so every one of those is named as lost, which sys() above doesn't need.
static void settings(s32 number, u32 a, u32 b, u32 c) {
    register s32 v1 __asm__("$3") = number;
    register u32 a0 __asm__("$4") = a;
    register u32 a1 __asm__("$5") = b;
    register u32 a2 __asm__("$6") = c;
    __asm__ volatile("syscall" : "+r"(v1), "+r"(a0), "+r"(a1), "+r"(a2) : : "memory", "$2", "$7", "$8", "$9", "$10",
                     "$11", "$12", "$13", "$14", "$15", "$24", "$25", "hi", "lo");
}

static u32 word_at(const u8* at) {
    return (u32)at[0] | (u32)at[1] << 8 | (u32)at[2] << 16 | (u32)at[3] << 24;
}

static void copy(u8* to, const u8* from, u32 bytes) {
    while (bytes--) {
        *to++ = *from++;
    }
}

// While Sony's kernel still answers: the numbers it keeps for programs' libraries.
void before(void) {
    for (u32 i = 0; i < 32; ++i) {
        handover.numbers[i] = (u32)sys(0x7A, 0x80000000 | i); // SifGetReg
    }
    handover.video_output = (u32)sys(0x4D, 0); // GetGsVParam
    settings(0x4B, (u32)&handover.settings, 0, 0); // GetOsdConfigParam
    if ((handover.settings >> 13) & 7) { // As a program's start asks: an early kernel hasn't the call
        settings(0x6F, (u32)handover.more_settings, 4, 0); // GetOsdConfigParam2: four bytes, from the first
    }
}

// An ELF file's parts go where they say. Where it starts, or 0.
static u32 load(const u8* file, u32 size) {
    if (size < 52 || word_at(file) != 0x464C457F) {
        return 0;
    }
    const u32 headers = word_at(file + 0x1C);
    const u32 header_size = file[0x2A] | (u32)file[0x2B] << 8;
    const u32 count = file[0x2C] | (u32)file[0x2D] << 8;
    for (u32 i = 0; i < count; ++i) {
        const u8* header = file + headers + i * header_size;
        if (word_at(header) != 1) {
            continue;
        }
        const u32 offset = word_at(header + 4), address = word_at(header + 8);
        const u32 in_file = word_at(header + 16), in_memory = word_at(header + 20);
        u8* to = (u8*)(0x80000000 | address);
        copy(to, file + offset, in_file);
        for (u32 at = in_file; at < in_memory; ++at) {
            to[at] = 0;
        }
    }
    return word_at(file + 0x18);
}

// The data cache is written back and the instruction cache emptied with the processor's own
// operations (ee/cache.S), run from addresses that go around the cache: FlushCache is a
// call through the kernel that's being replaced.
void renew_data_cache(void);
void renew_instruction_cache(void);
#define AROUND_THE_CACHE(function) ((void (*)(void))(((u32)(function) & 0x1FFFFFFF) | 0xA0000000))

static void renew_caches(void) {
    AROUND_THE_CACHE(renew_data_cache)();
    AROUND_THE_CACHE(renew_instruction_cache)();
}

static void stop(u32 colour) {
    stage(colour);
    for (;;) {
    }
}

// In kernel mode, interrupts off, on this program's own stack.
void take_over(void) {
    // Nothing of the old kernel's may run from here: its interrupts are turned off outright,
    // whatever its system call left them as. Its handlers are about to be written over.
    u32 status;
    __asm__ volatile("mfc0 %0, $12" : "=r"(status));
    __asm__ volatile("mtc0 %0, $12\nsync.p" : : "r"(status & ~0x00010001u)); // IE and EIE
    handover.status = status;
    stage(0x800000); // Blue: it got into kernel mode
    while (D6_CHCR & 0x100) { // What's on its way to the IOP goes first
    }

    // The kernel is the image's file KERNEL, found as the reset finds it (rom/reset.c)
    const struct Entry* directory = 0;
    for (const u8* at = image; at < image_end && !directory; at += 16) {
        if (word_at(at) == 0x45534552 && word_at(at + 4) == 0x00000054) {
            directory = (const struct Entry*)at; // "RESET"
        }
    }
    const struct Loaded* kernel = 0;
    u32 offset = 0, size = 0;
    for (const struct Entry* entry = directory; entry && entry->name[0] != 0; ++entry) {
        if (word_at((const u8*)entry->name) == 0x4E52454B && word_at((const u8*)entry->name + 4) == 0x00004C45) {
            kernel = (const struct Loaded*)(image + offset); // "KERNEL"
            size = entry->size;
        }
        offset += (entry->size + 15) & ~15u;
    }
    if (!kernel || kernel->magic != 0x4B4C4254) {
        stop(0x0000FF); // Red: it carries no kernel
    }

    handover.magic = HANDOVER;
    const u32 carried = (u32)first_end - (u32)first;
    handover.entry = carried ? load(first, carried) : FIRST_ENTRY;
    handover.gp = FIRST_GP;
#ifdef COLOURS
    handover.colours = 1;
#endif
#ifdef WATCH
    handover.watch = WATCH;
#endif
#ifdef REBOOT
    handover.reboot = REBOOT;
#endif
#ifdef WATCH_PRETEND
    handover.watch_pretend = WATCH_PRETEND;
#endif
#ifdef SHORT_CALLS
    handover.colours |= 2; // And the short way for system calls is left as it is
#endif
    copy((u8*)handover.name, (const u8*)FIRST_NAME, sizeof FIRST_NAME);
    if (!handover.entry) {
        stop(0x0000FF);
    }
    stage(0x808000); // Teal: the first program is in memory

    // The image's files lie after the kernel, on a boundary of 4 KB
    const u32 files = (kernel->load + kernel->memory + 0xFFF) & ~0xFFFu;
    if (files + (u32)(image_end - image) > 0x80074000) { // Where programs' libraries write
        stop(0x0000FF);
    }
    handover.files = files;
    handover.files_size = (u32)(image_end - image);
    copy((u8*)files, image, handover.files_size);

    copy((u8*)kernel->load, (const u8*)kernel, size);
    for (u8* at = (u8*)(kernel->load + size); at < (u8*)(kernel->load + kernel->memory); ++at) {
        *at = 0;
    }
    renew_caches();
    stage(0x008000); // Green: the kernel is in place
    enter(kernel->entry, &handover);
}
