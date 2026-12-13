// Loading a module: a program for the IOP in a file, which is put in memory wherever there's
// room, made right for where it was put, joined to the libraries it calls, and started
// (docs/iop/modules.md). The file is an ELF of the IOP's own kind, type 0xFF80: what loads
// is its second program header's, the first describes the module, and its sections of
// relocations say what to put right.

#include "core.h"

enum {
    KE_LINKERR = -200,
    KE_ILLEGAL_OBJECT = -201,
    KE_NOFILE = -203,
    KE_NO_MEMORY = -400,
};

s32 ioman_open(const char* name, s32 flags);
s32 ioman_close(s32 number);
s32 ioman_read(s32 number, void* to, s32 size);
s32 ioman_lseek(s32 number, s32 offset, s32 whence);
s32 enter_module(u32 entry, u32 gp, s32 argc, char** argv);
void not_written(void);

extern const u32 stdio_exports[], sysclib_exports[], intrman_exports[], timrman_exports[],
    ioman_exports[], thbase_exports[], sifcmd_exports[], sio2man_exports[],
    cdvdman_exports[];
static const u32* const libraries[] = {stdio_exports,   sysclib_exports, intrman_exports,
                                       timrman_exports, ioman_exports,   thbase_exports,
                                       sifcmd_exports,  sio2man_exports, cdvdman_exports};

// --- The file's parts.

struct Elf {
    u8 magic[4], more[12];
    u16 type, machine;
    u32 version, entry, programs_at, sections_at, flags;
    u16 size, program_size, programs, section_size, sections, names;
};
struct Program {
    u32 type, at, address, physical, in_file, in_memory, flags, align;
};
struct Section {
    u32 name, type, flags, address, at, size, link, info, align, each;
};
struct About { // What the first program header is of
    u32 info, entry, gp, text_size, data_size, bss_size;
};
enum { MODULE = 0xFF80, ABOUT = 0x70000080, LOADS = 1, RELOCATIONS = 9 };

// The file's fields are on no boundary a compiler can count on once it's in lent memory at
// a file's offsets, but every offset in a module's file is of whole words, and so is what's
// lent.
static u32 word(const u8* at) {
    return (u32)at[0] | (u32)at[1] << 8 | (u32)at[2] << 16 | (u32)at[3] << 24;
}

// --- Putting it right for where it is. Every address in a module is as if it were at 0.

static int relocate(const u8* file, const struct Elf* elf, u8* base) {
    for (u32 s = 0; s < elf->sections; ++s) {
        const struct Section* section =
            (const struct Section*)(file + elf->sections_at + s * elf->section_size);
        if (section->type != RELOCATIONS) {
            continue;
        }
        const u8* entries = file + section->at;
        const u32 count = section->size / 8;
        for (u32 i = 0; i < count; ++i) {
            u32* at = (u32*)(base + word(entries + i * 8));
            const u32 kind = word(entries + i * 8 + 4) & 0xFF;
            switch (kind) {
            case 2: // A whole address
                *at += (u32)base;
                break;
            case 4: // A jump's 26 bits
                *at = (*at & 0xFC000000) | ((((*at & 0x03FFFFFF) << 2) + (u32)base) >> 2 & 0x03FFFFFF);
                break;
            case 5: { // An address's high half: the low half is in the next of kind 6
                u32 low = 0;
                for (u32 next = i + 1; next < count; ++next) {
                    if ((word(entries + next * 8 + 4) & 0xFF) == 6) {
                        low = *(u32*)(base + word(entries + next * 8)) & 0xFFFF;
                        break;
                    }
                }
                const u32 address = (*at << 16) + (u32)(s32)(short)low + (u32)base;
                *at = (*at & 0xFFFF0000) | ((address + 0x8000) >> 16);
                break;
            }
            case 6: // And the low half
                *at = (*at & 0xFFFF0000) | ((*at + (u32)base) & 0xFFFF);
                break;
            default:
                say("tabula: a module has a relocation of a kind not written, ");
                say_hex(kind);
                say("\n");
                return 0;
            }
        }
    }
    return 1;
}

// --- Joining it to the libraries. A module has a table for each library it calls:
// 0x41E00000, 0, a version, the name, then for each function two instructions, a return and
// one that does nothing but hold the function's number. The return becomes a jump to the
// function.

static const u32* library_named(const u32* name) {
    for (u32 i = 0; i < sizeof libraries / sizeof libraries[0]; ++i) {
        if (libraries[i][3] == name[0] && libraries[i][4] == name[1]) {
            return libraries[i];
        }
    }
    return 0;
}

static int join(u32* from, u32* to) {
    for (u32* at = from; at + 5 < to; ++at) {
        if (at[0] != 0x41E00000 || at[1] != 0) {
            continue;
        }
        const u32* library = library_named(&at[3]);
        if (!library) {
            say("tabula: a module wants a library the core hasn't: ");
            say((const char*)&at[3]); // A name of eight letters runs into the first stub
            say("\n");
            return 0;
        }
        u32 functions = 0;
        while (library[5 + functions]) {
            ++functions;
        }
        for (at += 5; at + 1 < to && at[0]; at += 2) {
            const u32 number = at[1] & 0xFFFF;
            const u32 function = number < functions ? library[5 + number] : (u32)not_written;
            if (function == (u32)not_written) {
                say("tabula: a module wants a function that isn't written: ");
                say((const char*)&library[3]);
                say(" ");
                say_hex(number);
                say("\n");
            }
            at[0] = 0x08000000 | (function >> 2 & 0x03FFFFFF);
        }
    }
    return 1;
}

// --- Loading and starting.

static u32 loaded; // How many modules have been, which is each one's number

// Its arguments: the file's name, then each text of `arguments`, which has `size` bytes.
static char texts[512];
static char* pointers[34];

// What the thread that runs a module's start is to call, and what the start returned.
static struct Starting {
    u32 entry, gp;
    s32 count, answer;
} starting;

static void run_start(void) {
    starting.answer = enter_module(starting.entry, starting.gp, starting.count, pointers);
}

// The modules of the ROM that the core has its own of, built in: asking for one to be loaded
// starts it if it wasn't, and is answered with a module's number, as a load is.
static const struct BuiltIn {
    const char* name;
    void (*start)(void);
} built_in[] = {{"rom0:SIO2MAN", start_sio2}, {"rom0:MCMAN", start_card}, {"rom0:MCSERV", start_card}};

s32 load_module(const char* name, const char* arguments, u32 size, s32* result) {
    for (u32 i = 0; i < sizeof built_in / sizeof built_in[0]; ++i) {
        if (same_text(name, built_in[i].name)) {
            built_in[i].start();
            if (result) {
                *result = 0;
            }
            return (s32)++loaded;
        }
    }
    const s32 number = ioman_open(name, 1);
    if (number < 0) {
        return KE_NOFILE;
    }
    const s32 file_size = ioman_lseek(number, 0, 2);
    ioman_lseek(number, 0, 0);
    u8* file = file_size >= (s32)sizeof(struct Elf) ? lend((u32)file_size) : 0;
    if (!file || ioman_read(number, file, file_size) != file_size) {
        ioman_close(number);
        if (file) {
            take_back(file);
        }
        return file_size < (s32)sizeof(struct Elf) ? KE_ILLEGAL_OBJECT : KE_NO_MEMORY;
    }
    ioman_close(number);

    const struct Elf* elf = (const struct Elf*)file;
    const struct Program* programs = (const struct Program*)(file + elf->programs_at);
    if (word(file) != 0x464C457F || elf->type != MODULE || elf->programs < 2 ||
        programs[0].type != ABOUT || programs[1].type != LOADS) {
        take_back(file);
        return KE_ILLEGAL_OBJECT;
    }
    const struct About* about = (const struct About*)(file + programs[0].at);
    // What it needs is what the file says of its parts, which can be more than what loads
    u32 needs = about->text_size + about->data_size + about->bss_size;
    if (needs < programs[1].in_memory) {
        needs = programs[1].in_memory;
    }
    u8* base = lend(needs);
    if (!base) {
        take_back(file);
        return KE_NO_MEMORY;
    }
    copy(base, file + programs[1].at, programs[1].in_file);
    for (u32 i = programs[1].in_file; i < needs; ++i) {
        base[i] = 0;
    }
    const u32 entry = (u32)base + about->entry;
    const u32 gp = (u32)base + about->gp;
    if (!relocate(file, elf, base)) {
        take_back(base);
        take_back(file);
        return KE_ILLEGAL_OBJECT;
    }
    take_back(file);
    if (!join((u32*)base, (u32*)(base + programs[1].in_file))) {
        take_back(base);
        return KE_LINKERR;
    }

    s32 count = 0;
    u32 used = 0;
    pointers[count++] = texts;
    while (name[used] && used < 255) {
        texts[used] = name[used];
        ++used;
    }
    texts[used++] = 0;
    for (u32 i = 0; i < size && i < 252 && count < 33;) {
        pointers[count++] = &texts[used];
        while (i < size && i < 252 && arguments[i]) {
            texts[used++] = arguments[i++];
        }
        texts[used++] = 0;
        ++i;
    }
    pointers[count] = 0;

    // The start runs on a thread of its own, as Sony's was seen to: priority 8 and 2,048
    // bytes of stack. This thread sleeps until it has ended.
    starting = (struct Starting){entry, gp, count, 0};
    const struct Asked asked = {0x02000000, 0, (u32)run_start, 0x800, 8};
    const s32 thread = make_thread(&asked, 0);
    if (thread < 0) {
        take_back(base);
        return KE_NO_MEMORY;
    }
    thread_tells_at_end(thread, lib_thread_id());
    lib_start_thread(thread, 0);
    while (!thread_is_dormant(thread)) {
        lib_sleep_thread();
    }
    lib_delete_thread(thread);
    const s32 answer = starting.answer;
    if (result) {
        *result = answer;
    }
    if ((answer & 3) != 0) { // It asked not to be kept
        take_back(base);
    }
    return (s32)++loaded;
}

// --- The service a program's library asks to load one, 0x80000006: call 0 is given the size
// of the arguments, an address that isn't used here, the file's name in 252 bytes and the
// arguments in 252 more, and answers the module's number and what its start returned
// (PS2SDK's loadfile-common.h has the layout, and the wire was watched).

enum { LOAD_SERVICE = 0x80000006 };

struct Load {
    u32 size, address;
    char name[252], arguments[252];
};
static u32 load_buffer[(sizeof(struct Load) + 3) / 4];
static s32 load_answer[2];

// --- Call 1 of the same service puts a program for the EE in the EE's memory: it's given
// eight bytes it answers in, the file's name in 252 bytes and which of its parts in 252 more,
// "all" from every asker seen, and answers where the program starts and its gp, with 0 for a
// start when it couldn't (PS2SDK's loadfile-common.h). The file is an ELF's: each part that's
// to be loaded is read a piece at a time and sent where it says it goes, and what it wants
// cleared after is sent as nothing. A part goes by whole quadwords, so one has to start on a
// sixteenth byte, and up to fifteen bytes after its end are cleared with it.

enum { PIECE = 2048, EE_FIRST = 0x00080000, EE_END = 0x02000000 };
static u8 piece[PIECE] __attribute__((aligned(16)));

static u32 word_in(const u8* at) {
    return (u32)at[0] | (u32)at[1] << 8 | (u32)at[2] << 16 | (u32)at[3] << 24;
}

static u32 load_program(const char* name) {
    u8 header[52], part[32];
    const s32 file = ioman_open(name, 1);
    if (file < 0) {
        return 0;
    }
    u32 entry = 0;
    if (ioman_read(file, header, sizeof header) == (s32)sizeof header
        && word_in(header) == 0x464C457F) {
        entry = word_in(header + 0x18);
        const u32 parts = word_in(header + 0x1C), part_size = header[0x2A] | (u32)header[0x2B] << 8;
        const u32 count = header[0x2C] | (u32)header[0x2D] << 8;
        for (u32 i = 0; i < count && entry; ++i) {
            ioman_lseek(file, (s32)(parts + i * part_size), 0);
            if (ioman_read(file, part, sizeof part) != (s32)sizeof part) {
                entry = 0;
                break;
            }
            if (word_in(part) != 1) { // Only the parts that are loaded
                continue;
            }
            const u32 offset = word_in(part + 4), address = word_in(part + 8);
            const u32 in_file = word_in(part + 16), in_memory = word_in(part + 20);
            if ((address & 15) || address < EE_FIRST || in_memory > EE_END - address
                || in_file > in_memory) {
                entry = 0;
                break;
            }
            ioman_lseek(file, (s32)offset, 0);
            u32 done = 0;
            while (done < in_file) {
                const u32 now = in_file - done < PIECE ? in_file - done : PIECE;
                if (ioman_read(file, piece, (s32)now) != (s32)now) {
                    entry = 0;
                    break;
                }
                for (u32 at = now; at & 15; ++at) {
                    piece[at] = 0;
                }
                send_to_ee(piece, address + done, now);
                done += now;
            }
            done = (done + 15) & ~15u;
            for (u32 at = 0; at < PIECE; ++at) {
                piece[at] = 0;
            }
            while (entry && done < in_memory) {
                const u32 now = in_memory - done < PIECE ? in_memory - done : PIECE;
                send_to_ee(piece, address + done, now);
                done += now;
            }
        }
    }
    ioman_close(file);
    return entry;
}

struct ProgramAsked {
    u32 entry, gp;
    char name[252], part[252];
};

static void* load_service(u32 number, void* buffer, u32 size) {
    const struct Load* load = buffer;
    (void)size;
    load_answer[0] = KE_ILLEGAL_OBJECT;
    load_answer[1] = 0;
    if (number == 0) {
        load_answer[0] = load_module(load->name, load->arguments, load->size, &load_answer[1]);
    } else if (number == 1) {
        load_answer[0] = (s32)load_program(((const struct ProgramAsked*)buffer)->name);
    } else {
        say("tabula: the loading service was asked for a call not written, ");
        say_hex(number);
        say("\n");
    }
    return load_answer;
}

static struct Server load_server = {LOAD_SERVICE, load_service, load_buffer, 0};

void set_modules(void) {
    add_server(&load_server);
}
