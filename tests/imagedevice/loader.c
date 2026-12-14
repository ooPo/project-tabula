// For scripts/image-test, the EE's half: loads the device's module, restarts the IOP with
// the text it was built with, and loads the module that says where it is. Its lines go to
// the EE's own console port, as tests/modules/over.c's do and for the same reason.

#include <iopcontrol.h>
#include <kernel.h>
#include <loadfile.h>
#include <sifrpc.h>

static void say(const char* text) {
    for (; *text; ++text) {
        *(volatile unsigned char*)0x1000F180 = (unsigned char)*text;
    }
}

int main(void) {
    SifInitRpc(0);
    SifLoadFileInit();
#ifdef DEVICE
    say(SifLoadModule("host:device.irx", 0, NULL) >= 0 ? "image: the device's module is loaded\n"
                                                        : "image: the device's module didn't load\n");
#endif
    say("image: restarting with '" RESTART "'\n");
    SifLoadFileExit();
    SifExitRpc();
    SifIopReset(RESTART, 0);
    while (!SifIopSync()) {
    }
    say("image: the IOP is back\n");
    SifInitRpc(0);
    SifLoadFileInit();
    SifLoadModule("host:where.irx", 0, NULL);
    say("image: all finished\n");
    SleepThread();
    return 0;
}
