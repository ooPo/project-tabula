// For scripts/image-test, the EE's half: loads the device's module, restarts the IOP with
// the text it was built with, and loads the module that says where it is. Built with
// AS_MODULE, it doesn't ask for a restart: it has the running IOP load the ROM's UDNL as
// any module is loaded, with the image's name as its argument. Its lines go to
// the EE's own console port, as tests/modules/over.c's do and for the same reason.

#include <iopcontrol.h>
#include <kernel.h>
#include <loadfile.h>
#include <sifrpc.h>
#include <string.h>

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
#ifdef AS_MODULE
    {
        // Not waited for: an IOP that starts again never answers. The flag that says one
        // has started is put down first, and the kernel's words that say the link is up
        // are too, so that the library starts it again afterwards.
        static SifRpcClientData_t loading;
        static struct _lf_module_load_arg asked __attribute__((aligned(64)));
        while (SifBindRpc(&loading, 0x80000006, 0) < 0 || !loading.server) {
        }
        memset(&asked, 0, sizeof asked);
        strcpy(asked.path, "rom0:UDNL");
        strcpy(asked.args, AS_MODULE);
        asked.p.arg_len = sizeof AS_MODULE;
        say("image: loading rom0:UDNL as a module with '" AS_MODULE "'\n");
        *(volatile unsigned int*)0x1000F230 = 0x40000;
        SifCallRpc(&loading, 0, SIF_RPC_M_NOWAIT, &asked, sizeof asked, &asked, 8, NULL, NULL);
        for (volatile int i = 0; !(*(volatile unsigned int*)0x1000F230 & 0x40000); ++i) {
            if (i > 300000000) {
                say("image: no IOP said it had started\n");
                say("image: all finished\n");
                SleepThread();
            }
        }
        SifLoadFileExit();
        SifExitRpc();
        SifSetReg(0x80000002, 0);
        SifSetReg(0x80000000, 0);
    }
#else
    say("image: restarting with '" RESTART "'\n");
    SifLoadFileExit();
    SifExitRpc();
    SifIopReset(RESTART, 0);
    while (!SifIopSync()) {
    }
#endif
    say("image: the IOP is back\n");
    SifInitRpc(0);
    SifLoadFileInit();
    SifLoadModule("host:where.irx", 0, NULL);
    say("image: all finished\n");
    SleepThread();
    return 0;
}
