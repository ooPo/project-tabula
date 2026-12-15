// A disc's files, by name: `cdrom0:`. docs/iop/cdrom.md has what Sony's was watched to do.
//
// The disc's file system is ISO 9660 (ECMA-119), a public standard: a volume descriptor at
// sector 16 says where the root folder is, and a folder is a run of records, each with a
// name, where its file or folder starts and how long it is. Sectors come from the drive's
// own driver (cdvd.c), read as a module would read them.

#include "core.h"

// A read is sent to the drive eight sectors at a time, with sixteen tries, at the speed a
// module names with 1: what Sony's was watched to send for a file's read.
enum { SECTOR = 2048, RUN = 8, NAME_MOST = 40 };

static u8 sector[SECTOR] __attribute__((aligned(16))); // One sector, for what doesn't fit whole

// `count` sectors from `first`, to memory a word starts in. 0 if the drive wouldn't.
static int sectors(u32 first, u32 count, void* to) {
    static const struct ReadMode mode = {16, 1, 0, 0};
    while (count) {
        const u32 now = count < RUN ? count : RUN;
        lib_cd_disk_ready(0);
        if (!lib_cd_read(first, now, to, &mode)) {
            return 0;
        }
        lib_cd_sync(0);
        if (lib_cd_error()) {
            return 0;
        }
        first += now;
        count -= now;
        to = (u8*)to + now * SECTOR;
    }
    return 1;
}

// A folder's sector, or the volume's, in `sector`: kept from one question to the next, as
// Sony's keeps what it has read of a disc's folders, so that opening a file doesn't send
// the drive back over them each time. `sector` is used for a file's odd ends too, which
// aren't kept.
static u32 held = ~0u;

static int folder_sector(u32 which) {
    if (held != which) {
        held = ~0u;
        if (!sectors(which, 1, sector)) {
            return 0;
        }
        held = which;
    }
    return 1;
}

static u32 word_at(const u8* at) {
    return at[0] | (u32)at[1] << 8 | (u32)at[2] << 16 | (u32)at[3] << 24;
}

// The entry named `name`, `length` bytes, in the folder at `*first`, `*size` bytes long: a
// folder if `folder`, a file if not. Its own start and size take their place.
static int find(u32* first, u32* size, const char* name, u32 length, int folder) {
    for (u32 at = 0; at < *size; at += SECTOR) {
        if (!folder_sector(*first + at / SECTOR)) {
            return 0;
        }
        for (u32 in = 0; in < SECTOR && sector[in];) {
            const u8* record = &sector[in];
            const int is_folder = (record[25] & 2) != 0;
            if (record[32] == length && is_folder == folder) {
                u32 same = 0;
                while (same < length && record[33 + same] == (u8)name[same]) {
                    ++same;
                }
                if (same == length) {
                    *first = word_at(record + 2);
                    *size = word_at(record + 10);
                    return 1;
                }
            }
            in += record[0];
        }
    }
    return 0;
}

// Where the file `path` names starts, in sectors, and its size. The path is what follows the
// device's name: it begins with a backslash, folders are parted by backslashes, any number
// of them, names are taken letter for letter, and a file's name with no version is given
// `;1`. 0 if there's no such file.
int disc_file(const char* path, u32* first, u32* size) {
    if (*path != '\\' || !folder_sector(16) || sector[0] != 1 || sector[1] != 'C'
        || sector[2] != 'D' || sector[3] != '0' || sector[4] != '0' || sector[5] != '1') {
        return 0;
    }
    *first = word_at(sector + 156 + 2);
    *size = word_at(sector + 156 + 10);
    for (;;) {
        while (*path == '\\') {
            ++path;
        }
        char name[NAME_MOST + 2];
        u32 length = 0;
        int versioned = 0;
        for (; *path && *path != '\\'; ++path) {
            if (length >= NAME_MOST) {
                return 0;
            }
            versioned |= *path == ';';
            name[length++] = *path;
        }
        if (!length) {
            return 0;
        }
        if (*path) {
            if (!find(first, size, name, length, 1)) {
                return 0;
            }
            continue;
        }
        if (!versioned) {
            name[length++] = ';';
            name[length++] = '1';
        }
        return find(first, size, name, length, 0);
    }
}

// `size` bytes of the file that starts at sector `first`, from `at` bytes in.
int disc_read(u32 first, u32 at, void* to, u32 size) {
    u8* out = to;
    while (size) {
        const u32 in = at % SECTOR;
        if (in == 0 && size >= SECTOR && ((u32)out & 3) == 0) {
            const u32 whole = size / SECTOR;
            if (!sectors(first + at / SECTOR, whole, out)) {
                return 0;
            }
            out += whole * SECTOR;
            at += whole * SECTOR;
            size -= whole * SECTOR;
            continue;
        }
        const u32 now = size < SECTOR - in ? size : SECTOR - in;
        held = ~0u;
        if (!sectors(first + at / SECTOR, 1, sector)) {
            return 0;
        }
        copy(out, sector + in, now);
        out += now;
        at += now;
        size -= now;
    }
    return 1;
}
