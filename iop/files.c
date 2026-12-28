// The two services a program's start asks for: the heap's (0x80000003), which lends the IOP's
// memory and loads a file into it, and the file service (0x80000001). The calls' numbers and
// what's passed are PS2SDK's public ones (fileio-common.h, iopheap.h).
//
// The files there are: the console, for writing, as 0, 1 and 2; `rom0:`, the image's own files, for
// reading; `cdrom0:`, the disc's (disc.c); and in the emulator `host:`, which is the
// emulator's own (imports.S).

#include "core.h"
#include "handed.h"

#include "linkcalls.h"
// What a console's file service answered (probes/file.c), but for the last, not measured
enum { NO_SUCH_FILE = -2, NOT_OPEN = -9, NOT_ALLOWED = -13, NO_SUCH_DEVICE = -19,
       NOT_A_WAY_TO_SEEK = -22, TOO_MANY_OPEN = -24 };
enum { FOR_WRITING = 0x0002 };


// --- rom0: the image's directory is an entry of 16 bytes for each file, a name in ten and a
// size in the last four, found by its first name, and the files lie in its order from the
// image's start, each on the next 16 bytes (tools/mkrom).

struct Entry {
    char name[10];
    u16 extra;
    u32 size;
};

static const u8* file_in(const u8* rom, const char* name, u32* size) {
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

// Handed an IOP (handed.h), Tabula's own files are in the image carried in memory, and the
// ROM is another's: a name is looked for in the first and then in the second.
const u8* carried_file(const char* name, u32* size) {
    return HANDED->magic == WAS_HANDED ? file_in((const u8*)HANDED->at, name, size) : 0;
}

static const u8* rom_file(const char* name, u32* size) {
    const u8* file = carried_file(name, size);
    return file ? file : file_in((const u8*)0xBFC00000, name, size);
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

// --- The core's own files, called as IOMAN's are: the console for writing, as 0 and 1, and
// the ROM's files for reading, numbered from 2 as a console's are. 2 is also the console
// while no file has that number, which isn't a console's way: programs print errors there.

struct Open {
    const u8* file; // 0 when the number's free; ON_DISC for a disc's file
    u32 size, at;
    u32 sector; // A disc's file: where it starts, and `at` may then be anywhere, as an s32
};
#define ON_DISC ((const u8*)1)
#define ON_A_DEVICE ((const u8*)2) // A module's: its own functions do everything
#define THE_TERMINAL ((const u8*)3) // `tty:`, a file of no bytes: what's written goes to the console
enum { NO_FILE_ON_DISC = -1 }; // What Sony's answered for every name it didn't find (tests/disc)
enum { FIRST = 2, OPENS = 16, CHUNK = 1024 };
static struct Open opens[OPENS];
static u8 closed_disc[OPENS]; // The number was last a disc's file, closed since

// --- Devices a module adds (ioman's AddDrv), as Sony's were watched to be treated
// (docs/iop/devices.md). The structures are the module's and ioman's, in PS2SDK's public
// layouts (ioman.h): a device is a name and its functions, and each open file of it has a
// note the functions are given, with how it was opened, the number after the device's name,
// and a word that's the device's to keep.

struct Device;
struct File {
    s32 mode, unit;
    struct Device* device;
    void* kept;
};
struct Functions {
    s32 (*init)(struct Device*);
    s32 (*deinit)(struct Device*);
    void* format;
    s32 (*open)(struct File*, const char* name, s32 flags);
    s32 (*close)(struct File*);
    s32 (*read)(struct File*, void* to, s32 size);
    s32 (*write)(struct File*, const void* from, s32 size);
    s32 (*lseek)(struct File*, s32 offset, s32 whence);
};
struct Device {
    const char* name;
    u32 type, version;
    const char* description;
    const struct Functions* functions;
};
enum { DEVICES = 16 };
static struct Device* devices[DEVICES];
static struct File files[OPENS];

// Added whether it's there already or not, once its own start has answered 0 or more.
s32 lib_add_device(struct Device* device) {
    if (device->functions->init(device) < 0) {
        return -1;
    }
    for (u32 i = 0; i < DEVICES; ++i) {
        if (!devices[i]) {
            devices[i] = device;
            return 0;
        }
    }
    return -1;
}

// By its name: its end is called and it's taken off. Files open on it stay open.
s32 lib_delete_device(const char* name) {
    for (u32 i = DEVICES; i-- > 0;) {
        if (devices[i] && same_text(devices[i]->name, name)) {
            devices[i]->functions->deinit(devices[i]);
            devices[i] = 0;
            return 0;
        }
    }
    return -1;
}

// The device a path names, with the number after its name and what follows the colon: a
// path is the name, digits or none, and a colon. The last added of a name is found.
static struct Device* device_of(const char* path, s32* unit, const char** rest) {
    u32 colon = 0;
    while (path[colon] && path[colon] != ':') {
        ++colon;
    }
    if (!path[colon]) {
        return 0;
    }
    u32 length = colon;
    while (length && path[length - 1] >= '0' && path[length - 1] <= '9') {
        --length;
    }
    for (u32 i = DEVICES; i-- > 0;) {
        const char* name = devices[i] ? devices[i]->name : 0;
        u32 same = 0;
        while (name && same < length && name[same] == path[same]) {
            ++same;
        }
        if (name && same == length && !name[length]) {
            *unit = 0;
            for (u32 at = length; at < colon; ++at) {
                *unit = *unit * 10 + (path[at] - '0');
            }
            *rest = path + colon + 1;
            return devices[i];
        }
    }
    return 0;
}

static struct Open* opened(s32 number) {
    return number >= FIRST && number < OPENS && opens[number].file ? &opens[number] : 0;
}

// What follows the device in a path that names the disc: `cdrom`, any digits, a colon. The
// digits weren't looked at by Sony's: `cdrom:` and `cdrom1:` found the same files.
static const char* on_disc(const char* path) {
    const char* rest = after(path, "cdrom");
    while (rest && *rest >= '0' && *rest <= '9') {
        ++rest;
    }
    return rest && *rest == ':' ? rest + 1 : 0;
}

// The terminal, `tty`, any digits, a colon and anything after: Sony's opened them all, for
// reading too (probes/tty.c).
static int is_terminal(const char* path) {
    const char* rest = after(path, "tty");
    while (rest && *rest >= '0' && *rest <= '9') {
        ++rest;
    }
    return rest && *rest == ':';
}

s32 core_open(const char* name, s32 flags) {
    u32 size, sector = 0;
    s32 unit;
    const char* rest;
    struct Device* device = device_of(name, &unit, &rest);
    if (device) { // A module's device comes before the core's own of the same name
        for (int number = FIRST; number < OPENS; ++number) {
            if (!opens[number].file) {
                struct File* file = &files[number];
                file->mode = flags;
                file->unit = unit;
                file->device = device; // What the device kept there last is left
                const s32 result = device->functions->open(file, rest, flags);
                if (result < 0) {
                    return result;
                }
                opens[number] = (struct Open){ON_A_DEVICE, 0, 0, 0};
                return number;
            }
        }
        return TOO_MANY_OPEN;
    }
    const char* named = in_rom(name);
    const char* disc = on_disc(name);
    const u8* file = named ? rom_file(named, &size) : 0;
    if (disc) { // How it's opened isn't looked at: for writing too, as Sony's
        if (!disc_file(disc, &sector, &size)) {
            return NO_FILE_ON_DISC;
        }
        file = ON_DISC;
    } else if (is_terminal(name)) {
        file = THE_TERMINAL;
        size = 0;
    } else if (!named) {
        return NO_SUCH_DEVICE;
    } else if (!file) {
        return NO_SUCH_FILE;
    } else if (flags & FOR_WRITING) {
        return NOT_ALLOWED;
    }
    for (int number = FIRST; number < OPENS; ++number) {
        if (!opens[number].file) {
            opens[number] = (struct Open){file, size, 0, sector};
            return number;
        }
    }
    return TOO_MANY_OPEN;
}

s32 core_close(s32 number) {
    struct Open* open = opened(number);
    if (!open) {
        return NOT_OPEN;
    }
    if (open->file == ON_A_DEVICE) { // What its close answers isn't passed on
        files[number].device->functions->close(&files[number]);
    }
    closed_disc[number] = open->file == ON_DISC;
    open->file = 0;
    return number; // As a console's does
}

s32 core_read(s32 number, void* to, s32 size) {
    struct Open* open = opened(number);
    if (!open) {
        // A disc's file that was closed gave nothing, where a module's device's said it
        // wasn't open (tests/disc, tests/modules/device): why they differ isn't known
        return number >= 0 && number < OPENS && closed_disc[number] ? 0 : NOT_OPEN;
    }
    if (open->file == ON_A_DEVICE) {
        return files[number].device->functions->read(&files[number], to, size);
    }
    if (open->file == ON_DISC) { // Its place can be before the start or past the end: nothing's there
        if ((s32)open->at < 0 || open->at >= open->size || size <= 0) {
            return 0;
        }
        if ((u32)size > open->size - open->at) {
            size = (s32)(open->size - open->at);
        }
        if (!disc_read(open->sector, open->at, to, (u32)size)) {
            return 0;
        }
        open->at += (u32)size;
        return size;
    }
    if ((u32)size > open->size - open->at) {
        size = (s32)(open->size - open->at);
    }
    copy(to, open->file + open->at, (u32)size);
    open->at += (u32)size;
    return size;
}

s32 core_write(s32 number, const void* from, s32 size) {
    if (opened(number) && opened(number)->file == ON_A_DEVICE) {
        return files[number].device->functions->write(&files[number], from, size);
    }
    if (opened(number) && opened(number)->file == THE_TERMINAL) {
        for (s32 i = 0; i < size; ++i) {
            say_byte(((const char*)from)[i]);
        }
        return 0; // As Sony's answered, with the text on its console
    }
    if (opened(number) && opened(number)->file != ON_DISC) {
        return 0; // The ROM takes nothing
    }
    if (opened(number)) { // A disc's file: Sony's put the bytes on the console and said they were taken
        for (s32 i = 0; i < size; ++i) {
            say_byte(((const char*)from)[i]);
        }
        return size;
    }
    if (number < 0 || number > 2) {
        return NOT_OPEN;
    }
    for (s32 i = 0; i < size; ++i) {
        say_byte(((const char*)from)[i]); // By the core's own way: a handed IOP may have no port
    }
    return size;
}

s32 core_lseek(s32 number, s32 offset, s32 whence) {
    struct Open* open = opened(number);
    if (!open) {
        return NOT_OPEN;
    }
    if (open->file == ON_A_DEVICE) {
        return files[number].device->functions->lseek(&files[number], offset, whence);
    }
    if (whence < 0 || whence > 2) {
        return NOT_A_WAY_TO_SEEK;
    }
    if (open->file == ON_DISC) {
        // As watched of Sony's: any place is taken, and one from the end is the size less
        // what was asked, so that a negative number lands past the end
        open->at = (u32)(whence == 0 ? offset : whence == 1 ? (s32)open->at + offset
                                                            : (s32)open->size - offset);
        return (s32)open->at;
    }
    const s32 at = whence == 0 ? offset : whence == 1 ? (s32)open->at + offset
                                                      : (s32)open->size + offset;
    // Anywhere outside the file is its end, before its start too
    open->at = at < 0 || (u32)at > open->size ? open->size : (u32)at;
    return (s32)open->at;
}

// --- The file service: a program's calls, passed on through the imports (imports.S)

s32 ioman_open(const char* name, s32 flags);
s32 ioman_close(s32 number);
s32 ioman_read(s32 number, void* to, s32 size);
s32 ioman_write(s32 number, const void* from, s32 size);
s32 ioman_lseek(s32 number, s32 offset, s32 whence);

static u32 file_buffer[272] __attribute__((aligned(16)));
static s32 file_answer[4] __attribute__((aligned(16)));
static u8 chunk[CHUNK + 16] __attribute__((aligned(16)));

struct ReadEnds { // What a read sends back of the bytes that don't fill 16 at either end
    u32 size1, size2;
    u32 to1, to2;
    u8 bytes1[16], bytes2[16];
};
static struct ReadEnds ends __attribute__((aligned(16)));

// The bytes before the EE's memory comes to 16 and those after its last whole 16 go back in
// `ends`, for the program's library to put in place, and the rest straight to its memory.
static s32 read_to_ee(s32 number, u32 to, u32 size, u32 ends_at) {
    u32 done = 0;
    int ended = 0;
    ends.size1 = ends.size2 = 0;
    ends.to1 = to;
    u32 first = (16 - (to & 15)) & 15;
    if (first > size) {
        first = size;
    }
    if (first) {
        const s32 got = ioman_read(number, ends.bytes1, (s32)first);
        if (got < 0) {
            return got;
        }
        ends.size1 = done = (u32)got;
        ended = (u32)got < first;
    }
    while (!ended && size - done >= 16) {
        const u32 now = size - done > CHUNK ? CHUNK : (size - done) & ~15u;
        const s32 got = ioman_read(number, chunk, (s32)now);
        if (got < 0) {
            return got;
        }
        const u32 whole = (u32)got & ~15u;
        send_to_ee(chunk, to + done, whole);
        done += whole;
        if ((u32)got < now) { // The file's end: what's past the last whole 16 goes in `ends`
            ended = 1;
            ends.size2 = (u32)got - whole;
            copy(ends.bytes2, chunk + whole, ends.size2);
        }
    }
    if (!ended && size > done) {
        const s32 got = ioman_read(number, ends.bytes2, (s32)(size - done));
        if (got < 0) {
            return got;
        }
        ends.size2 = (u32)got;
    }
    ends.to2 = to + done;
    send_to_ee(&ends, ends_at, sizeof ends);
    return (s32)(done + ends.size2);
}

// The bytes before the EE's memory comes to 16 arrive with the call, and the rest are fetched
// from the EE.
static s32 write_from_ee(s32 number, u32 from, u32 size, u32 with_call, const u8* first) {
    s32 done = 0;
    if (with_call > size) {
        with_call = size;
    }
    if (with_call) {
        done = ioman_write(number, first, (s32)with_call);
        if (done < 0) {
            return done;
        }
    }
    from += with_call;
    for (u32 left = size - with_call; left;) {
        const u32 now = left > CHUNK ? CHUNK : left;
        fetch_from_ee(from, chunk, now);
        const s32 got = ioman_write(number, chunk, (s32)now);
        if (got < 0) {
            return got;
        }
        done += got;
        from += now, left -= now;
    }
    return done;
}

static void* file_service(u32 number, void* buffer, u32 size) {
    const u32* given = buffer;
    (void)size;
    switch (number) {
    case 0: file_answer[0] = ioman_open((const char*)&given[1], (s32)given[0]); break;
    case 1: file_answer[0] = ioman_close((s32)given[0]); break;
    case 2: file_answer[0] = read_to_ee((s32)given[0], given[1], given[2], given[3]); break;
    case 3:
        file_answer[0] =
            write_from_ee((s32)given[0], given[1], given[2], given[3], (const u8*)&given[4]);
        break;
    case 4: file_answer[0] = ioman_lseek((s32)given[0], (s32)given[1], (s32)given[2]); break;
    case 0xFF:
        // Two games ask this of the ROM's service before they bring their own, which has
        // it. Sony's ROM's says it doesn't know the code, and what comes back starts with 0
        say("tabula: the file service is asked for call 0xff, which a ROM's hasn't got\n");
        file_answer[0] = 0;
        break;
    default:
        say("tabula: the file service has no call ");
        say_hex(number);
        say("\n");
        file_answer[0] = -1;
    }
    return file_answer;
}

static struct Server heap_server = {HEAP_SERVICE, heap_service, heap_buffer, {0}};
static struct Server file_server = {FILE_SERVICE, file_service, file_buffer, {0}};

// The heap's service is LOADFILE's in the boot list, and the file service FILEIO's, which an
// image may bring its own of.
void set_heap_service(void) {
    add_server(&heap_server);
}

void set_files(void) {
    add_server(&file_server);
}
