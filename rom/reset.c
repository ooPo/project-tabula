// The EE's part of the reset, in C: find the kernel in the ROM's directory, copy it to where
// it says it runs, and go there. It runs from the ROM itself, so it keeps nothing but what's on
// its stack.
//
// The directory is the format Sony's ROMs use (tools/mkrom): entries of 16 bytes, a name of
// ten, two bytes not used here and a size, the first of them named RESET for the file at the
// ROM's start, each file following the last at the next 16 bytes. It's found by its first name.

typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;

struct Entry {
    u32 name[2]; // Eight of the name's ten letters, as two words
    u16 name_end;
    u16 extra;
    u32 size;
};

// What a file that's loaded and run begins with (ee/start.S).
struct Loaded {
    u32 magic;  // "TBLK"
    u32 load;   // Where its first byte goes
    u32 entry;  // Where it starts
    u32 memory; // All it needs from there, its file and what it wants cleared after
};

#define ROM_BASE 0xBFC00000u
#define ROM_SIZE 0x00400000u
#define SERIAL (*(volatile u8*)0xB000F180) // The EE's serial port, which takes a letter

static void say(const char* text) {
    while (*text) {
        SERIAL = (u8)*text++;
    }
}

static void stop(const char* why) {
    say("tabula: the reset stops: ");
    say(why);
    say("\n");
    for (;;) {
    }
}

void reset_main(void) {
    const struct Entry* directory = 0;
    for (u32 at = 0; at < ROM_SIZE && !directory; at += 16) {
        const struct Entry* entry = (const struct Entry*)(ROM_BASE + at);
        if (entry->name[0] == 0x45534552 && entry->name[1] == 0x00000054 && entry->name_end == 0) {
            directory = entry; // "RESET"
        }
    }
    if (!directory) {
        stop("the ROM has no directory");
    }

    u32 offset = 0;
    const struct Loaded* kernel = 0;
    u32 size = 0;
    for (const struct Entry* entry = directory; entry->name[0] != 0; ++entry) {
        if (entry->name[0] == 0x4E52454B && entry->name[1] == 0x00004C45 && entry->name_end == 0) {
            kernel = (const struct Loaded*)(ROM_BASE + offset); // "KERNEL"
            size = entry->size;
        }
        offset += (entry->size + 15) & ~15u;
    }
    if (!kernel) {
        stop("the ROM has no KERNEL");
    }
    if (kernel->magic != 0x4B4C4254 || size > kernel->memory) {
        stop("KERNEL isn't one of ours");
    }

    const u32* from = (const u32*)kernel;
    u32* to = (u32*)kernel->load;
    u32* const end = (u32*)(kernel->load + kernel->memory);
    for (u32 words = (size + 3) / 4; words != 0; --words) {
        *to++ = *from++;
    }
    while (to < end) {
        *to++ = 0;
    }
    ((void (*)(u32))kernel->entry)(0); // With nothing handed over (ee/handover.h)
    stop("the kernel came back");
}
