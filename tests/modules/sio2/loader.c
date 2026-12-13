// The EE's half of the watch of SIO2MAN: has the ROM's loaded, as a program does, then loads
// module.c's module from host: and says when loading returned.

#include <kernel.h>
#include <loadfile.h>
#include <sifrpc.h>
#include <stdio.h>

int main(void) {
    printf("watch: loading\n");
    SifInitRpc(0);
    SifLoadFileInit();
    const int driver = SifLoadModule("rom0:SIO2MAN", 0, NULL);
    printf("watch: loading the ROM's SIO2MAN returned-a-number %d\n", driver > 0);
    const int again = SifLoadModule("rom0:SIO2MAN", 0, NULL);
    printf("watch: loading it again returned-a-number %d\n", again > 0);
    const int id = SifLoadModule("host:module.irx", 0, NULL);
    printf("watch: load-returned-a-number %d\n", id > 0);
    for (volatile int i = 0; i < 20000000; ++i) {
    }
    printf("watch: all finished\n");
    SleepThread();
    return 0;
}
