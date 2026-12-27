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


#include "irx.h"
#include "linkcalls.h"

// --- Joining it to the libraries. A module has a table for each library it calls:
// 0x41E00000, 0, a version, the name, then for each function two instructions, a return and
// one that does nothing but hold the function's number. The return becomes a jump to the
// function.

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
        library_called_by(library, at);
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

// What the thread that runs a module's start is to call, with the module's arguments, and
// what the start returned. The arguments are the file's name, then each text of
// `arguments`, which has `size` bytes. One is lent for each start, at the top of memory
// where Sony's was watched to have them, and taken back after: a start may load another
// module before it's done with its own arguments (tests/modules/calls).
struct Starting {
    u32 entry, gp;
    s32 count, answer;
    char* pointers[34];
    char texts[512];
};

static void run_start(struct Starting* starting) {
    starting->answer = enter_module(starting->entry, starting->gp, starting->count, starting->pointers);
}

// MCSERV has nothing of its own to start: the cards' server is in the ROM's MCMAN, a
// module file (modules/mcman.c). The newer protocol's three names are served the same way:
// XMCMAN is MCMAN's file, which goes by the name it's started under: the ROM has it once,
// because the image has to fit under a console's programs when it's carried in (console/takeover.c).
static void no_start(void) {
}

// The modules of the ROM that the core has its own of, built in: asking for one to be loaded
// starts it if it wasn't, and is answered with a module's number, as a load is.
static const struct BuiltIn {
    const char* name;
    void (*start)(void);
} built_in[] = {{"rom0:SIO2MAN", start_sio2},
               {"rom0:MCSERV", no_start},
               {"rom0:XSIO2MAN", start_sio2},
               {"rom0:XMCSERV", no_start}};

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
    // The newer card module is the older one's file, which goes by the name it's started under
    const s32 number = ioman_open(same_text(name, "rom0:XMCMAN") ? "rom0:MCMAN" : name, 1);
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
    const s32 answer = start_module(file, name, arguments, size, result);
    take_back(file);
    return answer < 0 ? answer : (s32)++loaded;
}

s32 start_module(const u8* file, const char* name, const char* arguments, u32 size, s32* result) {
    const struct Elf* elf = (const struct Elf*)file;
    const struct Program* programs = (const struct Program*)(file + elf->programs_at);
    if (word(file) != 0x464C457F || elf->type != MODULE || elf->programs < 2 ||
        programs[0].type != ABOUT || programs[1].type != LOADS) {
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
        return KE_NO_MEMORY;
    }
    copy(base, file + programs[1].at, programs[1].in_file);
    for (u32 i = programs[1].in_file; i < needs; ++i) {
        base[i] = 0;
    }
    const u32 entry = (u32)base + about->entry;
    const u32 gp = (u32)base + about->gp;
    u32 unknown = 0;
    if (!relocate(file, elf, base, &unknown)) {
        say("tabula: a module has a relocation of a kind not written, ");
        say_hex(unknown);
        say("\n");
        take_back(base);
        return KE_ILLEGAL_OBJECT;
    }
    if (!join((u32*)base, (u32*)(base + programs[1].in_file))) {
        forget_callers(base, base + needs);
        take_back(base);
        return KE_LINKERR;
    }

    struct Starting* starting = lib_allocate(1, sizeof *starting, 0);
    if (!starting) {
        forget_callers(base, base + needs);
        take_back(base);
        return KE_NO_MEMORY;
    }
    char* const texts = starting->texts;
    char** const pointers = starting->pointers;
    s32 count = 0;
    u32 used = 0;
    if (name) {
        pointers[count++] = texts;
        while (name[used] && used < 255) {
            texts[used] = name[used];
            ++used;
        }
        texts[used++] = 0;
    }
    for (u32 i = 0; name && i < size && i < 252 && count < 33;) {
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
    starting->entry = entry, starting->gp = gp, starting->count = count, starting->answer = 0;
    const struct Asked asked = {0x02000000, 0, (u32)run_start, 0x800, 8};
    const s32 thread = make_thread(&asked, 0);
    if (thread < 0) {
        take_back(starting);
        take_back(base);
        return KE_NO_MEMORY;
    }
    thread_tells_at_end(thread, lib_thread_id());
    lib_start_thread(thread, (u32)starting);
    while (!thread_is_dormant(thread)) {
        lib_sleep_thread();
    }
    lib_delete_thread(thread);
    const s32 answer = starting->answer;
    take_back(starting);
    if (result) {
        *result = answer;
    }
    if ((answer & 3) != 0) { // It asked not to be kept
        forget_callers(base, base + needs);
        take_back(base);
    }
    return 0;
}

// modload's ReBootStart: a module asks for the IOP to be started again, with the words the
// EE's request has (servers.c). BIOS 2.00's was watched to start again with the image the
// words name, as for the EE's (tests/restart's sixth case); the second argument was 0 there
// and nothing is known of another. It doesn't return.
s32 lib_reboot_start(const char* text, u32 flag) {
    (void)flag;
    restart_with(text);
}

// modload's LoadStartModule: a module loads and starts another.
s32 lib_load_start_module(const char* name, s32 size, const char* arguments, s32* result) {
    return load_module(name, arguments, size > 0 ? (u32)size : 0, result);
}

// --- The service a program's library asks to load one, 0x80000006: call 0 is given the size
// of the arguments, an address that isn't used here, the file's name in 252 bytes and the
// arguments in 252 more, and answers the module's number and what its start returned
// (PS2SDK's loadfile-common.h has the layout, and the wire was watched).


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

enum { PIECE = 2048, WINDOW = 16384, EE_FIRST = 0x00080000, EE_END = 0x02000000 };
static u8 piece[PIECE] __attribute__((aligned(16)));

// The file is read 16 KB at a time from places that are multiples of that, whatever part of
// it is wanted: Sony's was watched to read a program from a disc so, eight sectors to a
// read, from the file's start on. A read of the size of a part's piece, from where the part
// happens to start, went to the drive a sector at a time, and took a CD's program three
// quarters of a second longer than Sony's.
static u8 window[WINDOW] __attribute__((aligned(16), section(".bss.after")));
static u32 window_at, window_holds;

// Where in the window the file's byte `from` is, with the window read for it, and how many
// bytes of the file follow it there: none if the file hasn't got the byte.
static u32 program_window(s32 file, u32 from, const u8** at) {
    const u32 base = from & ~(u32)(WINDOW - 1);
    if (base != window_at || !window_holds) {
        ioman_lseek(file, (s32)base, 0);
        const s32 got = ioman_read(file, window, WINDOW);
        window_at = base;
        window_holds = got > 0 ? (u32)got : 0;
    }
    *at = window + (from - base);
    return from - base < window_holds ? window_holds - (from - base) : 0;
}

static int program_bytes(s32 file, u32 from, u8* to, u32 size) {
    while (size) {
        const u8* at;
        const u32 here = program_window(file, from, &at);
        if (!here) {
            return 0;
        }
        const u32 now = size < here ? size : here;
        for (u32 i = 0; i < now; ++i) {
            to[i] = at[i];
        }
        to += now;
        from += now;
        size -= now;
    }
    return 1;
}

static u32 word_in(const u8* at) {
    return (u32)at[0] | (u32)at[1] << 8 | (u32)at[2] << 16 | (u32)at[3] << 24;
}

static u32 load_program(const char* name) {
    enum { PARTS_MOST = 16 };
    u8 header[52];
    static u8 headers[PARTS_MOST][32];
    const s32 file = ioman_open(name, 1);
    if (file < 0) {
        return 0;
    }
    u32 entry = 0;
    window_holds = 0;
    if (program_bytes(file, 0, header, sizeof header) && word_in(header) == 0x464C457F) {
        entry = word_in(header + 0x18);
        const u32 parts = word_in(header + 0x1C), part_size = header[0x2A] | (u32)header[0x2B] << 8;
        const u32 count = header[0x2C] | (u32)header[0x2D] << 8;
        // The parts' headers all at once, before any part: they're at the file's start, and
        // going back for each one sent a CD's drive to the start and out again
        if (count > PARTS_MOST) {
            entry = 0;
        }
        for (u32 i = 0; i < count && entry; ++i) {
            if (!program_bytes(file, parts + i * part_size, headers[i], sizeof headers[i])) {
                entry = 0;
            }
        }
        for (u32 i = 0; i < count && entry; ++i) {
            const u8* part = headers[i];
            // Only the parts that are loaded, and that have anything: one game's program has
            // a second part of no size at address 0, and Sony's loads the program
            if (word_in(part) != 1 || !word_in(part + 20)) {
                continue;
            }
            const u32 offset = word_in(part + 4), address = word_in(part + 8);
            const u32 in_file = word_in(part + 16), in_memory = word_in(part + 20);
            if ((address & 15) || address < EE_FIRST || in_memory > EE_END - address
                || in_file > in_memory) {
                entry = 0;
                break;
            }
            u32 done = 0;
            while (done < in_file) {
                // Whole quadwords go to the EE from the window itself, as much as it holds:
                // copying each byte to send it took as long as the reading did. A part that
                // starts off a word in its file, and a part's last bytes, go by `piece`.
                const u8* at;
                u32 now = program_window(file, offset + done, &at);
                if (now > in_file - done) {
                    now = in_file - done;
                }
                if (!now) {
                    entry = 0;
                    break;
                }
                if (((u32)at & 3) == 0 && now >= 16) {
                    now &= ~15u;
                    send_to_ee(at, address + done, now);
                } else {
                    now = now < PIECE ? now : PIECE;
                    for (u32 i = 0; i < now; ++i) {
                        piece[i] = at[i];
                    }
                    for (u32 i = now; i & 15; ++i) {
                        piece[i] = 0;
                    }
                    send_to_ee(piece, address + done, now);
                }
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
    } else if (number == 6) {
        // A module that's in the IOP's memory already, where the program's library sent
        // it: PS2SDK's public _lf_module_buffer_load_arg has where, the arguments' size,
        // 252 bytes unused and the arguments. Sony's was watched to name it "LBbyEE", to
        // give it a number only if it starts, and to leave the second word of its answer
        // as the call before left it when it doesn't (tests/modules/frombuffer).
        const struct FromMemory {
            u32 at, size;
            char unused[252], arguments[252];
        }* from = buffer;
        static s32 last_result;
        const s32 answer = start_module((const u8*)from->at, "LBbyEE", from->arguments, from->size, &last_result);
        load_answer[0] = answer < 0 ? answer : (s32)++loaded;
        load_answer[1] = last_result;
    } else {
        say("tabula: the loading service was asked for a call not written, ");
        say_hex(number);
        say("\n");
    }
    return load_answer;
}

static struct Server load_server = {LOAD_SERVICE, load_service, load_buffer, {0}};

void set_modules(void) {
    set_heap_service();
    add_server(&load_server);
}
