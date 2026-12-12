// The two services a program's start asks for: the heap's (0x80000003), which lends the IOP's
// memory and loads a file into it, and the file service (0x80000001). The calls' numbers and
// what's passed are PS2SDK's public ones (fileio-common.h, iopheap.h).
//
// Files so far: the console, for writing, as 0, 1 and 2; and `rom0:`, the image's own files,
// for reading. Nothing has yet opened one of those: only the console's writing and the heap's
// three calls have been used by a program.

#include "core.h"

enum { HEAP_SERVICE = 0x80000003, FILE_SERVICE = 0x80000001 };
enum { NO_SUCH_FILE = -2, NOT_OPEN = -9, TOO_MANY_OPEN = -24 }; // Not measured: errno's own

#define CONSOLE (*(volatile u8*)0xBF802023)

// --- rom0: the image's directory is an entry of 16 bytes for each file, a name in ten and a
// size in the last four, found by its first name, and the files lie in its order from the
// image's start, each on the next 16 bytes (tools/mkrom).

struct Entry {
    char name[10];
    u16 extra;
    u32 size;
};

static const u8* rom_file(const char* name, u32* size) {
    const u8* const rom = (const u8*)0xBFC00000;
    const struct Entry* entry = (const struct Entry*)rom;
    while (!same_text(entry->name, "RESET")) {
        ++entry;
    }
    for (u32 offset = 0; entry->name[0]; offset += (entry->size + 15) & ~15u, ++entry) {
        char whole[11] = {0};
        copy(whole, entry->name, 10);
        if (same_text(whole, name)) {
            *size = entry->size;
            return rom + offset;
        }
    }
    return 0;
}

static const char* after(const char* text, const char* start) {
    while (*start) {
        if (*text++ != *start++) {
            return 0;
        }
    }
    return text;
}

// A file's name in the ROM, from a path that names the ROM: `rom0:` or, as PS2SDK's start asks
// for ROMVER, `rom:`. 0 for any other path.
static const char* in_rom(const char* path) {
    const char* name = after(path, "rom0:");
    return name ? name : after(path, "rom:");
}

// --- The heap's service

static u32 heap_buffer[64 + 4] __attribute__((aligned(16)));
static u32 heap_answer[4] __attribute__((aligned(16)));

static void* heap_service(u32 number, void* buffer, u32 size) {
    const u32* given = buffer;
    (void)size;
    switch (number) {
    case 1: heap_answer[0] = (u32)lend(given[0]) & 0x00FFFFFF; break;
    case 2: heap_answer[0] = (u32)take_back((void*)given[0]); break;
    case 3: { // A file's whole contents, to the address given
        u32 bytes;
        const char* name = in_rom((const char*)&given[1]);
        const u8* file = name ? rom_file(name, &bytes) : 0;
        if (file) {
            copy((void*)(given[0] | 0x80000000), file, bytes);
        }
        heap_answer[0] = file ? 0 : (u32)-1;
        break;
    }
    default: stop("a call the heap's service hasn't got");
    }
    return heap_answer;
}

// --- The file service

struct Open {
    const u8* file; // 0 when the number's free
    u32 size, at;
};
enum { FIRST = 3, OPENS = 16, CHUNK = 1024 };
static struct Open opens[OPENS];

static u32 file_buffer[272] __attribute__((aligned(16)));
static s32 file_answer[4] __attribute__((aligned(16)));
static u8 chunk[CHUNK + 16] __attribute__((aligned(16)));

struct ReadEnds { // What a read sends back of the bytes that don't fill 16 at either end
    u32 size1, size2;
    u32 to1, to2;
    u8 bytes1[16], bytes2[16];
};
static struct ReadEnds ends __attribute__((aligned(16)));

static s32 open(const char* name) {
    u32 size;
    const char* named = in_rom(name);
    const u8* file = named ? rom_file(named, &size) : 0;
    if (!file) {
        return NO_SUCH_FILE;
    }
    for (int number = FIRST; number < OPENS; ++number) {
        if (!opens[number].file) {
            opens[number] = (struct Open){file, size, 0};
            return number;
        }
    }
    return TOO_MANY_OPEN;
}

// The bytes before the EE's memory comes to 16 and those after its last whole 16 go back in
// `ends`, for the program's library to put in place, and the rest straight to its memory.
static s32 read(struct Open* open, u32 to, u32 size, u32 ends_at) {
    if (size > open->size - open->at) {
        size = open->size - open->at;
    }
    const u8* from = open->file + open->at;
    u32 left = size;
    ends.size1 = (16 - (to & 15)) & 15;
    if (ends.size1 > left) {
        ends.size1 = left;
    }
    ends.to1 = to;
    copy(ends.bytes1, from, ends.size1);
    from += ends.size1, to += ends.size1, left -= ends.size1;
    while (left >= 16) {
        const u32 now = left > CHUNK ? CHUNK : left & ~15u;
        copy(chunk, from, now);
        send_to_ee(chunk, to, now);
        from += now, to += now, left -= now;
    }
    ends.size2 = left;
    ends.to2 = to;
    copy(ends.bytes2, from, left);
    send_to_ee(&ends, ends_at, sizeof ends);
    open->at += size;
    return (s32)size;
}

// The console takes what's written. The bytes before the EE's memory comes to 16 arrive with
// the call, and the rest are fetched from the EE.
static s32 write_console(const u32* given) {
    const u32 size = given[2], with_call = given[3];
    const u8* bytes = (const u8*)&given[4];
    for (u32 i = 0; i < with_call && i < size; ++i) {
        CONSOLE = bytes[i];
    }
    u32 from = given[1] + with_call;
    for (u32 left = size > with_call ? size - with_call : 0; left;) {
        const u32 now = left > CHUNK ? CHUNK : left;
        fetch_from_ee(from, chunk, now);
        for (u32 i = 0; i < now; ++i) {
            CONSOLE = chunk[i];
        }
        from += now, left -= now;
    }
    return (s32)size;
}

static void* file_service(u32 number, void* buffer, u32 size) {
    const u32* given = buffer;
    struct Open* file = given[0] >= FIRST && given[0] < OPENS && opens[given[0]].file
                            ? &opens[given[0]] : 0;
    (void)size;
    switch (number) {
    case 0: file_answer[0] = open((const char*)&given[1]); break;
    case 1:
        file_answer[0] = file ? 0 : NOT_OPEN;
        if (file) {
            file->file = 0;
        }
        break;
    case 2: file_answer[0] = file ? read(file, given[1], given[2], given[3]) : NOT_OPEN; break;
    case 3: file_answer[0] = given[0] < FIRST ? write_console(given) : NOT_OPEN; break;
    case 4: {
        const s32 offset = (s32)given[1];
        if (file) {
            const s32 at = given[2] == 0 ? offset
                           : given[2] == 1 ? (s32)file->at + offset : (s32)file->size + offset;
            file->at = at < 0 ? 0 : (u32)at > file->size ? file->size : (u32)at;
        }
        file_answer[0] = file ? (s32)file->at : NOT_OPEN;
        break;
    }
    default:
        say("tabula: the file service has no call ");
        say_hex(number);
        say("\n");
        file_answer[0] = -1;
    }
    return file_answer;
}

static struct Server heap_server = {HEAP_SERVICE, heap_service, heap_buffer, 0};
static struct Server file_server = {FILE_SERVICE, file_service, file_buffer, 0};

void set_files(void) {
    add_server(&heap_server);
    add_server(&file_server);
}
