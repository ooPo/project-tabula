// What a program's first questions about the memory cards come to under Sony's modules: the
// ROM's SIO2MAN, MCMAN and MCSERV loaded, then PS2SDK's libmc asked to start and to say
// what's in each slot. Run in Project Emotion's emulator with its log of the link
// (--watch-sif) and of the registers (--trace-io), with a card in and with none.
//
// Build: scripts/ps2dev mips64r5900el-ps2-elf-gcc ... -lmc -lkernel (see the Makefile's
// probes); it's an experiment, not a probe, and never for a console's card.

#include <kernel.h>
#include <libmc.h>
#include <loadfile.h>
#include <sifrpc.h>
#include <stdio.h>

int main(void) {
    printf("watch: starting\n");
    SifInitRpc(0);
    SifLoadFileInit();
    printf("watch: SIO2MAN %d\n", SifLoadModule("rom0:SIO2MAN", 0, NULL) > 0);
    printf("watch: MCMAN %d\n", SifLoadModule("rom0:MCMAN", 0, NULL) > 0);
    printf("watch: MCSERV %d\n", SifLoadModule("rom0:MCSERV", 0, NULL) > 0);
    printf("watch: mcInit returned %d\n", mcInit(MC_TYPE_MC));
    for (int round = 0; round < 2; ++round) {
        for (int slot = 0; slot < 2; ++slot) {
            int type = -99, free = -99, format = -99, result = -99;
            const int asked = mcGetInfo(slot, 0, &type, &free, &format);
            printf("watch: asked\n");
            const int sync = mcSync(0, NULL, &result);
            printf("watch: slot %d: asked %d, sync %d, result %d, type %d, free %d, format %d\n",
                   slot, asked, sync, result, type, free, format);
        }
    }
    printf("watch: all finished\n");
    SleepThread();
    return 0;
}
