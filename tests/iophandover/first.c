// For scripts/iop-handover-test: the whole way through ps2mcp, in the emulator, with this
// program standing in for the one thing the emulator hasn't got, a host to ask ps2mcp to
// run the hand-over's module (docs/history/iop-handover.md).
//
// It's the first program of Tabula's kernel, handed the EE under Sony's BIOS with the
// kernel's watch on. Started the first time, it has Sony's IOP load the hand-over's
// module, as ps2mcp would at the host's asking, and sleeps. The core comes up and raises
// ps2mcp's "start again" flag; nothing answers it, so the kernel's watch starts the first
// program again. Started with the flag up, it puts ps2mcp's own loader, which it carries
// as built, where that's linked, and starts it as a program starts another: from there on
// it's ps2mcp's loader, unchanged, that finds the flag and makes its cold start.

#include <kernel.h>
#include <loadfile.h>
#include <sifrpc.h>
#include <string.h>

#define SMFLG (*(volatile unsigned int*)0x1000F230)
enum { START_AGAIN = 0x200 };

extern const unsigned char loader[]; // ps2mcp.elf, as built (loader.S)

static void say(const char* text) {
    for (; *text; ++text) {
        *(volatile unsigned char*)0x1000F180 = (unsigned char)*text;
    }
}

static unsigned int word(const unsigned char* at) {
    return at[0] | at[1] << 8 | at[2] << 16 | (unsigned int)at[3] << 24;
}

int main(void) {
    if (SMFLG & START_AGAIN) {
        // An ELF file's program headers: each that loads says where from, where to, how
        // much of the file and how much of memory
        const unsigned int headers = word(loader + 28), count = loader[44] | loader[45] << 8;
        say("first: started again with the flag up: ps2mcp's loader takes over\n");
        for (unsigned int i = 0; i < count; ++i) {
            const unsigned char* header = loader + headers + 32 * i;
            if (word(header) == 1) {
                memcpy((void*)word(header + 8), loader + word(header + 4), word(header + 16));
                memset((void*)(word(header + 8) + word(header + 16)), 0, word(header + 20) - word(header + 16));
            }
        }
        FlushCache(0);
        FlushCache(2);
        static char name[] = "host:ps2mcp.elf";
        static char* arguments[] = {name};
        ExecPS2((void*)word(loader + 24), (void*)LOADER_GP, 1, arguments);
    }
    say("first: asking the IOP to load the hand-over's module\n");
    SifInitRpc(0);
    static SifRpcClientData_t loading;
    static struct _lf_module_load_arg asked __attribute__((aligned(64)));
    while (SifBindRpc(&loading, 0x80000006, 0) < 0 || !loading.server) {
    }
    memset(&asked, 0, sizeof asked);
    strcpy(asked.path, "host:iopover.irx");
    SifCallRpc(&loading, 0, SIF_RPC_M_NOWAIT, &asked, sizeof asked, &asked, 8, NULL, NULL);
    SleepThread();
    return 0;
}
