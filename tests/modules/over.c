// For scripts/module-test --over: before a test's own loader runs, the IOP is restarted
// with an image that has Tabula's modules in the places of Sony's own, so that the test's
// module then runs over them (docs/history/milestone-4.md). The loader's main is renamed to
// test_main by the build, and its printf to over_printf: the emulator reads Sony's console
// at fixed places in Sony's modules, which move when a piece of another size is in the
// list, so the loader's lines go to the EE's own console port.

#include <iopcontrol.h>
#include <kernel.h>
#include <sifrpc.h>
#include <stdarg.h>
#include <stdio.h>

int test_main(void);

int over_printf(const char* format, ...) {
    char line[256];
    va_list arguments;
    va_start(arguments, format);
    const int length = vsnprintf(line, sizeof line, format, arguments);
    va_end(arguments);
    for (const char* at = line; *at; ++at) {
        *(volatile unsigned char*)0x1000F180 = (unsigned char)*at;
    }
    return length;
}

int main(void) {
    SifInitRpc(0);
    SifIopReset("rom0:UDNL cdrom0:\\OVER.IMG;1", 0);
    while (!SifIopSync()) {
    }
    SifInitRpc(0);
    return test_main();
}
