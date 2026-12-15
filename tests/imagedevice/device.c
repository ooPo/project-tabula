// For scripts/image-test: a device a module adds, which holds an image of modules in memory
// and serves it as a file, so that a restart of Sony's IOP can be told to take its image
// from there (docs/history/console-iop.md, stage A). On a console the image can't come from a disc
// of ours, and every device but the ROM and the drive is one a module added, which is gone
// when the IOP stops. The question is whether the image is read before that.
//
// The image comes from the emulator's host: here, read once at the start. Every call the
// device is made says so by the emulator's console port, which needs no module to be alive.

#include <ioman.h>
#include <loadcore.h>
#include <sysmem.h>

int over_printf(const char* format, ...);

static iop_device_t device;
static unsigned char* image;
static int size, at, reads_made, bytes_read;

static int nothing(void) {
    return 0;
}
static int refuses(void) {
    over_printf("image: the device is asked for something else\n");
    return -1;
}
static int opens(iop_file_t* file, const char* name, int flags) {
    over_printf("image: the device is opened, name '%s' flags %x\n", name, flags);
    at = 0;
    return 0;
}
static int closes(iop_file_t* file) {
    over_printf("image: the device is closed after %d reads of %d bytes in all\n", reads_made, bytes_read);
    return 0;
}
static int reads(iop_file_t* file, void* to, int wanted) {
    const int given = wanted < size - at ? wanted : size - at;
    for (int i = 0; i < given; ++i) {
        ((unsigned char*)to)[i] = image[at + i];
    }
    at += given;
    ++reads_made;
    bytes_read += given;
    return given;
}
static int seeks(iop_file_t* file, int offset, int mode) {
    at = mode == 0 ? offset : mode == 1 ? at + offset : size + offset;
    over_printf("image: the device is asked to seek, offset %d mode %d: now at %d of %d\n", offset, mode, at, size);
    return at;
}

static iop_device_ops_t ops = {(void*)nothing, (void*)nothing, (void*)refuses, opens,          closes,
                               reads,          (void*)refuses, seeks,          (void*)refuses, (void*)refuses,
                               (void*)refuses, (void*)refuses, (void*)refuses, (void*)refuses, (void*)refuses,
                               (void*)refuses, (void*)refuses};

int _start(int argc, char* argv[]) {
    const int file = open("host:OVER.IMG", O_RDONLY);
    if (file < 0) {
        over_printf("image: no host:OVER.IMG\n");
        return 1;
    }
    size = lseek(file, 0, 2);
    lseek(file, 0, 0);
    image = AllocSysMemory(0, size, 0);
    const int got = image ? read(file, image, size) : -1;
    close(file);
    device.name = "img";
    device.type = IOP_DT_FS;
    device.version = 1;
    device.desc = "An image in memory";
    device.ops = &ops;
    over_printf("image: %d bytes held of %d, and adding the device returns %d\n", got, size, AddDrv(&device));
    return 0; // Stays
}
