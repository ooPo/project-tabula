// A module that asks for the IOP to be started again from the IOP's side, with modload's
// ReBootStart, as a loader's own module does when its host asks for a restart
// (docs/iop/restart.md). It asks from a thread, a while after its start has returned, so
// that the program that loaded it has its answer first.

#include <irx.h>
#include <loadcore.h>
#include <modload.h>
#include <stdio.h>
#include <thbase.h>

IRX_ID("Tabula_restart_asker", 1, 1);

static void asks(void* arg) {
    (void)arg;
    DelayThread(100000);
    printf("watch: the module asks\n");
    ReBootStart("rom0:UDNL cdrom0:\\LISTED.IMG;1", 0);
    printf("watch: which returned\n");
}

int _start(int argc, char* argv[]) {
    (void)argc;
    (void)argv;
    static iop_thread_t thread = {TH_C, 0, asks, 0x1000, 40};
    StartThread(CreateThread(&thread), 0);
    return MODULE_RESIDENT_END;
}
