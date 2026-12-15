// For scripts/module-test --handover: before a test's own loader runs, the IOP is handed to
// Tabula's core by the hand-over's module (console/iopover, docs/history/iop-handover.md), under
// whatever BIOS the emulator was given, and then restarted as ps2mcp's loader restarts it
// at a cold start. The test's module then runs on the core. The loader's main is renamed
// to test_main by the build. What's said here goes to the EE's own console port, with a
// name the test's lines haven't.

#include <iopcontrol.h>
#include <kernel.h>
#include <loadfile.h>
#include <sifrpc.h>
#include <string.h>

int test_main(void);

#define SMFLG (*(volatile unsigned int*)0x1000F230) // The link's flags: the EE's writes clear
enum { STARTED = 0x40000, LOADING = 0x80000006 };

static void say(const char* text) {
    for (; *text; ++text) {
        *(volatile unsigned char*)0x1000F180 = (unsigned char)*text;
    }
}

static SifRpcClientData_t loading;
static struct _lf_module_load_arg asked __attribute__((aligned(64)));

int main(void) {
    SifInitRpc(0);
    while (SifBindRpc(&loading, LOADING, 0) < 0 || !loading.server) {
        for (volatile int i = 0; i < 100000; ++i) {
        }
    }
    // The module never answers: the IOP that would have is gone. So the call isn't waited
    // for, and the flag that says an IOP has started is put down first and looked at after.
    memset(&asked, 0, sizeof asked);
    strcpy(asked.path, "host:iopover.irx");
    {
        static const char digits[] = "0123456789abcdef";
        char text[] = "handover: the IOP takes commands at 00000000\n";
        const unsigned int at = *(volatile unsigned int*)0x1000F210;
        for (int i = 0; i < 8; ++i) {
            text[36 + i] = digits[(at >> (28 - 4 * i)) & 15];
        }
        say(text);
    }
    SMFLG = STARTED;
    SifCallRpc(&loading, 0, SIF_RPC_M_NOWAIT, &asked, sizeof asked, &asked, 8, NULL, NULL);
    for (volatile int i = 0; !(SMFLG & STARTED); ++i) {
        if (i > 200000000) {
            say("handover: the IOP didn't say it had started\n");
            SleepThread();
        }
    }
    say("handover: the IOP says it has started\n");
    while (!SifIopReset("", 0)) {
    }
    while (!SifIopSync()) {
    }
    say("handover: and again after a restart\n");
    SifInitRpc(0);
    return test_main();
}
