// What Sony's IOP does with a device a module adds to its files, seen in the emulator:
// watched, not measured (docs/design.md). The module adds a device of its own, whose every
// function says what it was given and answers a number that tells it apart, and opens,
// reads and closes files on it by ioman's calls. The EE's half, loader.c, loads it.

#include <ioman.h>
#include <loadcore.h>
#include <stdio.h>

static iop_device_t device;
static int open_answers, init_answers;
static void* kept;

static int init(iop_device_t* given) {
    printf("watch:   init given-the-device %d\n", given == &device);
    return init_answers;
}
static int deinit(iop_device_t* given) {
    printf("watch:   deinit given-the-device %d\n", given == &device);
    return 0;
}
static int opens(iop_file_t* file, const char* name, int flags) {
    printf("watch:   open name '%s' flags %x mode %x unit %d its-device %d private %x\n", name,
           flags, file->mode, file->unit, file->device == &device,
           (unsigned)(kept ? file->privdata : 0)); // The first finds whatever was there
    file->privdata = (void*)0x5150;
    kept = file;
    return open_answers;
}
static int closes(iop_file_t* file) {
    printf("watch:   close the-same-file %d private %x\n", file == kept, (unsigned)file->privdata);
    return 77;
}
static int reads(iop_file_t* file, void* to, int size) {
    printf("watch:   read the-same-file %d to-the-caller's %d size %d\n", file == kept, to != 0, size);
    return 1234;
}
static int writes(iop_file_t* file, void* from, int size) {
    return -55 - size; // And says nothing: the emulator loses what's printed from inside a write
}
static int seeks(iop_file_t* file, int offset, int mode) {
    printf("watch:   lseek offset %d mode %d\n", offset, mode);
    return 4321;
}
static int other(void) {
    printf("watch:   another of its functions\n");
    return -1;
}

static iop_device_ops_t ops = {init,          deinit,        (void*)other, opens,         closes,
                               reads,         writes,        seeks,        (void*)other,  (void*)other,
                               (void*)other,  (void*)other,  (void*)other, (void*)other,  (void*)other,
                               (void*)other,  (void*)other};

int _start(int argc, char* argv[]) {
    static char buffer[32];
    device.name = "watched";
    device.type = IOP_DT_FS;
    device.version = 1;
    device.desc = "A device to watch";
    device.ops = &ops;
    printf("watch: open-before-it's-added %d\n", open("watched0:file", O_RDONLY));
    init_answers = -1;
    printf("watch: add-with-an-init-that-fails %d\n", AddDrv(&device));
    printf("watch: open-after-that %d\n", open("watched0:file", O_RDONLY));
    init_answers = 0;
    printf("watch: add %d\n", AddDrv(&device));
    printf("watch: add-again %d\n", AddDrv(&device));

    const int file = open("watched3:FOLDER\\NAME.EXT;1", O_RDONLY);
    printf("watch: open-returns-a-number-of-2-or-more %d\n", file >= 2);
    printf("watch: read %d\n", read(file, buffer, 20));
    printf("watch: lseek %d\n", lseek(file, -5, 2));
    const int second = open("watched:plain", O_WRONLY | O_CREAT);
    printf("watch: a-second-open-is-the-next-number %d\n", second == file + 1);
    // Of no bytes: the emulator takes what any write on the IOP is given for the console's
    printf("watch: write %d\n", write(second, buffer, 0));
    printf("watch: close-the-second %d\n", close(second));
    printf("watch: close %d\n", close(file));
    printf("watch: read-after-close %d\n", read(file, buffer, 20));
    printf("watch: open-with-a-long-unit %d\n", open("watched12:x", O_RDONLY) >= 2);
    printf("watch: open-in-capitals %d\n", open("WATCHED0:x", O_RDONLY));
    printf("watch: open-with-no-colon %d\n", open("watched0", O_RDONLY));
    open_answers = -7;
    printf("watch: open-that-the-device-refuses %d\n", open("watched0:refused", O_RDONLY));
    open_answers = 0;
    const int again = open("watched0:again", O_RDONLY);
    printf("watch: the-refused-open's-number-is-given-again %d\n", again == file + 1);

    printf("watch: delete-a-name-not-there %d\n", DelDrv("nothere"));
    printf("watch: delete %d\n", DelDrv("watched"));
    printf("watch: read-a-file-of-the-deleted-device %d\n", read(again, buffer, 20));
    printf("watch: open-after-delete %d\n", open("watched0:file", O_RDONLY));
    printf("watch: delete-again %d\n", DelDrv("watched"));
    return MODULE_RESIDENT_END;
}
