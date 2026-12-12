// The EE's half of the watch: loads watch.c's module from host: and says what loading
// returned.

#include <kernel.h>
#include <loadfile.h>
#include <sifrpc.h>
#include <stdio.h>

int main(void) {
    int result = 0x1234;
    printf("watch: loading\n");
    SifInitRpc(0);
    printf("watch: file-init-returns %d\n", SifLoadFileInit());
    const int id = SifLoadModule("host:module.irx", 0, NULL);
    printf("watch: load-returns %d\n", id);
    const int second = SifLoadStartModule("host:module.irx", 10, "one\0two\0x", &result);
    printf("watch: second-load-returns %d and the start %d\n", second, result);
    printf("watch: a-missing-file-returns %d\n", SifLoadModule("host:none.irx", 0, NULL));
    printf("watch: a-file-that-isn't-a-module-returns %d\n", SifLoadModule("rom0:ROMVER", 0, NULL));
    printf("watch: all finished\n");
    SleepThread();
    return 0;
}
