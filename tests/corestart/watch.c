// What a module finds when it's started in the place of SYSMEM or of LOADCORE, the two the
// IOP's start runs before there's a loader, a thread or a library: the registers it's handed,
// what they point at, and the state of the machine around it (docs/iop/corestart.md). It
// imports nothing and prints on the emulator's port for the IOP's console. The same module
// goes in under either name; scripts/core-watch says which.
//
// What a pointer into the ROM points at isn't printed, but for text: the ROM is Sony's. Nor
// is any word in memory that isn't a small number, an address or the mark of a table or a
// file: memory holds Sony's code by then, and none of it is for keeping. Such a word prints
// as "-". RETURNS is what the module answers its starter.

#include <irx.h>

IRX_ID("Tabula_corestart_watch", 1, 1);

extern unsigned kept[34];
int _start(int argc, char* argv[]);

static void put(char c) { *(volatile unsigned char*)0xBF802023 = (unsigned char)c; }

static void say(const char* text) {
    while (*text) {
        put(*text++);
    }
}

static void hex(unsigned value) {
    for (int shift = 28; shift >= 0; shift -= 4) {
        put("0123456789abcdef"[(value >> shift) & 15]);
    }
}

// Main memory by any of its three names, or the ROM by any of its three; 0 for anything else
static int kind(unsigned address) {
    const unsigned plain = address & 0x1FFFFFFF, top = address >> 28;
    if (address & 3 || !(top == 0 || top == 8 || top == 0xA || top == 0x9 || top == 0xB)) {
        return 0;
    }
    return plain >= 0x100 && plain < 0x200000 ? 1 : plain >= 0x1FC00000 && plain < 0x20000000 ? 2 : 0;
}

static int text_at(const unsigned char* at) { // How long a run of printable text is here
    int length = 0;
    while (length < 60 && at[length] >= ' ' && at[length] <= '~') {
        ++length;
    }
    return length >= 4 ? length : 0;
}

static void look(const char* name, unsigned address, int words, int deeper) {
    const int what = kind(address);
    if (!what) {
        return;
    }
    const int length = text_at((const unsigned char*)address);
    if (length) {
        say("watch: at-");
        say(name);
        say(" text \"");
        for (int i = 0; i < length; ++i) {
            put(((const char*)address)[i]);
        }
        say("\"\n");
    }
    if (what == 2) {
        say("watch: at-");
        say(name);
        say(" is the ROM's\n");
        return;
    }
    const unsigned* at = (const unsigned*)address;
    // A place a word of the handed things points at is shown only if it's a library's
    // table, a module's file, or begins with an address or nothing: anything else may be code.
    if (!deeper && name[0] == 'w' && at[0] != 0x41C00000 && at[0] != 0x464C457F && at[0] && !kind(at[0])) {
        say("watch: at-");
        say(name);
        say(" holds other things\n");
        return;
    }
    say("watch: at-");
    say(name);
    say(" words");
    const int table = at[0] == 0x41C00000; // A library's table: its name is in the fourth and fifth
    for (int i = 0; i < words; ++i) {
        const unsigned word = at[i];
        put(' ');
        if (word < 0x10000 || kind(word) || word == 0x41C00000 || word == 0x464C457F ||
            (table && (i == 3 || i == 4))) {
            hex(word);
        } else {
            put('-');
        }
    }
    put('\n');
    for (int i = 0; deeper && i < words; ++i) {
        const unsigned plain = at[i] & 0x1FFFFFFF; // Not into this module itself
        const int own = plain >= ((unsigned)_start & 0x1FFFFFFF) - 0x40 && plain < ((unsigned)kept & 0x1FFFFFFF) + 136;
        if (kind(at[i]) && at[i] != address && !own) {
            static char inner[] = "word-00";
            inner[5] = (char)('0' + i / 10);
            inner[6] = (char)('0' + i % 10);
            say("watch: ");
            say(name);
            put(' ');
            say(inner);
            say(" points\n");
            look(inner, at[i], 8, 0);
        }
    }
}

// PAD and CLEARED make the module bigger, in its data and in what's cleared for it, to see
// what of what's handed on moves with a module's size.
#ifdef PAD
static volatile char pad[PAD] = {1};
#endif
#ifdef CLEARED
static volatile char cleared[CLEARED];
#endif

int watch(unsigned* saved) {
#ifdef PAD
    pad[0] = 2;
#endif
#ifdef CLEARED
    cleared[0] = 2;
#endif
    static const char* const names[] = {
        "zero", "at", "v0", "v1", "a0", "a1", "a2", "a3", "t0", "t1", "t2", "t3", "t4", "t5", "t6", "t7",
        "s0",   "s1", "s2", "s3", "s4", "s5", "s6", "s7", "t8", "t9", "k0", "k1", "gp", "sp", "fp", "ra",
    };
    say("watch: started at ");
    hex((unsigned)_start);
    say(" status ");
    hex(saved[32]);
    put('\n');
    for (int i = 2; i < 32; ++i) {
        say("watch: ");
        say(names[i]);
        put(' ');
        hex(saved[i]);
        put('\n');
    }
    for (int i = 4; i < 8; ++i) {
        look(names[i], saved[i], 16, 1);
    }
    // What LOADCORE's place is handed was seen to hold a count in its seventh word and the
    // address of that many addresses in its eighth: each is said to be in the ROM or in
    // memory, and whether a module's file begins there.
    if (kind(saved[4]) == 1) {
        const unsigned* handed = (const unsigned*)saved[4];
        if (handed[6] && handed[6] < 64 && kind(handed[7]) == 1) {
            const unsigned* list = (const unsigned*)handed[7];
            say("watch: the-list");
            for (unsigned i = 0; i < handed[6] + 1; ++i) {
                put(' ');
                if (!kind(list[i])) {
                    hex(list[i]);
                    continue;
                }
                say(kind(list[i]) == 2 ? "rom" : "memory");
                say(*(const unsigned*)list[i] == 0x464C457F ? "-file" : "-other");
            }
            put('\n');
        }
    }
    // In LOADCORE's place: what's in SYSMEM's place has its library's table where the fourth
    // word points, and its calls say what memory it holds as taken at this moment. The
    // calls' numbers are PS2SDK's public ones (sysmem.h): 6 the size, 7 the largest free
    // stretch, 8 all that's free, 9 the start of the block an address is in, 10 its size.
    if (kind(saved[4]) == 1 && kind(((const unsigned*)saved[4])[3]) == 1 &&
        *(const unsigned*)((const unsigned*)saved[4])[3] == 0x41C00000) {
        const unsigned* handed = (const unsigned*)saved[4];
        const unsigned* table = (const unsigned*)handed[3];
        unsigned count = 0;
        while (table[5 + count]) {
            ++count;
        }
        say("watch: sysmem's-table has-calls ");
        hex(count);
        say(" version ");
        hex(table[2]);
        put('\n');
        if (count >= 9) {
            say("watch: sysmem size ");
            hex(((unsigned (*)(void))table[5 + 6])());
            say(" largest-free ");
            hex(((unsigned (*)(void))table[5 + 7])());
            say(" free ");
            hex(((unsigned (*)(void))table[5 + 8])());
            put('\n');
        }
        if (count >= 11) {
            const unsigned places[] = {0, 0x400, 0x800, 0x1000, (unsigned)_start & 0x1FFFFFFF, ((unsigned)_start & 0x1FFFFFFF) + 0x10000,
                                       0x80000, 0xFFF00, 0x100000, handed[7], handed[4], handed[4] + handed[5] - 4,
                                       handed[4] + handed[5] + 0x1000, 0x1F0000, 0x1FFF00};
            for (unsigned i = 0; i < sizeof places / sizeof places[0]; ++i) {
                say("watch: sysmem block-of ");
                hex(places[i]);
                say(" starts ");
                hex(((unsigned (*)(unsigned))table[5 + 9])(places[i]));
                say(" size ");
                hex(((unsigned (*)(unsigned))table[5 + 10])(places[i]));
                put('\n');
            }
        }
    }
    look("sp", saved[29], 16, 0);
    look("gp", saved[28], 8, 0);

    static const struct {
        const char* name;
        unsigned address;
    } registers[] = {
        {"interrupt-mask", 0xBF801074},  {"interrupt-control", 0xBF801078}, {"dma-control", 0xBF8010F0},
        {"dma-interrupts", 0xBF8010F4}, {"dma-control-2", 0xBF801570},     {"dma-interrupts-2", 0xBF801574},
        {"link-ee-flag", 0xBD000020},   {"link-iop-flag", 0xBD000030},     {"link-ee-word", 0xBD000000},
        {"link-iop-word", 0xBD000010},
        {"link-out-control", 0xBF801528}, {"link-in-control", 0xBF801538}, {"link-in-address", 0xBF801530},
        {"link-in-count", 0xBF801534},
    };
    for (unsigned i = 0; i < sizeof registers / sizeof registers[0]; ++i) {
        say("watch: ");
        say(registers[i].name);
        put(' ');
        hex(*(volatile unsigned*)registers[i].address);
        put('\n');
    }

    // Which parts of memory hold anything, in pieces of 64 KB from the bottom: 1 for any word
    // that isn't zero. And the first page, where the processor's vectors are, in pieces of 256
    // bytes.
    say("watch: memory-in-use ");
    for (unsigned piece = 0; piece < 32; ++piece) {
        const unsigned* at = (const unsigned*)(0x80000000 + piece * 0x10000);
        int any = 0;
        for (unsigned i = 0; i < 0x4000 && !any; ++i) {
            any = at[i] != 0;
        }
        put(any ? '1' : '0');
    }
    say("\nwatch: first-page-in-use ");
    for (unsigned piece = 0; piece < 16; ++piece) {
        const unsigned* at = (const unsigned*)(0x80000000 + piece * 0x100);
        int any = 0;
        for (unsigned i = 0; i < 0x40 && !any; ++i) {
            any = at[i] != 0;
        }
        put(any ? '1' : '0');
    }
    say("\nwatch: returns ");
    hex(RETURNS);
    put('\n');
    return RETURNS;
}
