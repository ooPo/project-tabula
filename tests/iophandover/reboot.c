// For scripts/reboot-test's "both handed": Tabula's kernel was handed the EE under Sony's
// BIOS, and this, its first program, has Sony's IOP hand itself to Tabula's core, with one
// restart on it as ps2mcp's loader makes. Then it asks the kernel for a reboot. The core's
// own restart would bring the core back; the kernel asks it to give the IOP back first
// (iop/handed.h), so what's to be seen after is the console's ROM starting both processors.

#include <iopcontrol.h>
#include <kernel.h>
#include <loadfile.h>
#include <sifrpc.h>
#include <string.h>

#define SMFLG (*(volatile unsigned int*)0x1000F230)
enum { STARTED = 0x40000 };

static void say(const char* text) {
    for (; *text; ++text) {
        *(volatile unsigned char*)0x1000F180 = (unsigned char)*text;
    }
}

int main(void) {
    static SifRpcClientData_t loading;
    static struct _lf_module_load_arg asked __attribute__((aligned(64)));
    SifInitRpc(0);
    while (SifBindRpc(&loading, 0x80000006, 0) < 0 || !loading.server) {
    }
    memset(&asked, 0, sizeof asked);
    strcpy(asked.path, "host:iopover.irx");
    SMFLG = STARTED;
    SifCallRpc(&loading, 0, SIF_RPC_M_NOWAIT, &asked, sizeof asked, &asked, 8, NULL, NULL);
    while (!(SMFLG & STARTED)) {
    }
    while (!SifIopReset("", 0)) {
    }
    while (!SifIopSync()) {
    }
    say("both: the core has the IOP, and has restarted once: asking for the reboot\n");
    __asm__ volatile("li $3, 0x1FF\nsyscall\n");
    say("both: came back\n");
    SleepThread();
    return 0;
}
