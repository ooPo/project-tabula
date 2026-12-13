// Restarts the IOP with the image scripts/core-watch names, which has a module of ours in
// the place of SYSMEM or of LOADCORE, and says whether the IOP ever comes back
// (docs/iop/corestart.md). It prints on the EE's serial port.

#include <iopcontrol.h>
#include <kernel.h>
#include <sifrpc.h>

static void say(const char* text) {
    while (*text) {
        *(volatile unsigned char*)0x1000F180 = (unsigned char)*text++;
    }
}

int main(void) {
    SifInitRpc(0);
    say("watch: asks for " IMAGE "\n");
    SifIopReset("rom0:UDNL cdrom0:\\" IMAGE ".IMG;1", 0);
    for (int tries = 0; tries < 4000000 && !SifIopSync(); ++tries) {
    }
    say(SifIopSync() ? "watch: the IOP is back\n" : "watch: the IOP isn't back\n");
    say("watch: all finished\n");
    SleepThread();
    return 0;
}
