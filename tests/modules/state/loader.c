// The EE's half of the watch of the boot modes and the system's flag: loads module.c's
// module from host: and says when loading returned.

#include <kernel.h>
#include <loadfile.h>
#include <sifrpc.h>
#include <stdio.h>

int main(void) {
    printf("watch: loading\n");
    SifInitRpc(0);
    SifLoadFileInit();
    const int id = SifLoadModule("host:module.irx", 0, NULL);
    printf("watch: load-returned-a-number %d\n", id > 0);
    for (volatile int i = 0; i < 20000000; ++i) {
    }
    printf("watch: all finished\n");
    SleepThread();
    return 0;
}
