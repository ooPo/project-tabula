// The second half of the watch of LoadExecPS2: the program first.c's asks the kernel for. It
// says what it was given and what's left of the first: its arguments, its thread, the
// first's semaphore and thread, and whether the IOP still has the first's module.

#include <kernel.h>
#include <loadfile.h>
#include <sifrpc.h>
#include <stdio.h>
#include <stdlib.h>

enum { SERVER = 0x7AB01A };

static int found(void) {
    static SifRpcClientData_t client;
    for (int tries = 0; tries < 20; ++tries) {
        if (SifBindRpc(&client, SERVER, 0) < 0) {
            return -1;
        }
        if (client.server) {
            return 1;
        }
        for (volatile int i = 0; i < 100000; ++i) {
        }
    }
    return 0;
}


// Call 0x70 made by its number: it reads the picture's interrupt mask, and nothing of
// PS2SDK's own makes it.
static u32 call_0x70(void) {
    register u32 number asm("v1") = 0x70;
    register u32 answer asm("v0");
    __asm__ volatile("syscall" : "=r"(answer) : "r"(number) : "memory");
    return answer;
}

// The same function at the same address as first.c's, which gave it for call 0x70: never
// called by name here.
__attribute__((section(".marked"), noinline, used)) u32 marked(void) {
    return 0x4D41524B;
}

int main(int argc, char* argv[]) {
    register u32 sp asm("sp");
    const u32 stack = sp;
    printf("watch: the second program starts with %d arguments\n", argc);
    // The three words a program's library keeps in the kernel, as the loader left them
    const u32 address = (u32)SifGetReg(0x80000000), ours = (u32)SifGetReg(0x80000001);
    printf("watch: of the link's words as the second starts, the IOP's address is the IOP's "
           "own now %d, the EE's address is under the programs' memory %d, commands are marked "
           "started %d, and the first's marked word has its mark %d\n",
           address != 0 && address == (u32)SifGetReg(2), ours != 0 && ours < 0x100000,
           (int)SifGetReg(0x80000002), SifGetReg(0x80000010) == 0x1A7AB004);
    {
        int kept = 0;
        for (int word = 4; word < 32; ++word) {
            kept += word != 0x10 && (u32)SifGetReg(0x80000000 | word) == 0x1A7AB100u + word;
        }
        printf("watch: of the link's words 4 to 31 but that one, %d of 27 have the first's marks; "
               "word 3 is %x, and word 32 reads %x\n",
               kept, (unsigned)SifGetReg(0x80000003), (unsigned)SifGetReg(0x80000020));
    }
    printf("watch: call 0x70 still answers the first program's mark %d\n", call_0x70() == 0x4D41524B);
    for (int i = 0; i < argc && i < 3; ++i) {
        printf("watch: argument %d is \"%s\"\n", i, argv[i]);
    }
    const int semaphore = argc > 3 ? atoi(argv[3]) : -1;
    const int dormant = argc > 4 ? atoi(argv[4]) : -1;
    const int module = argc > 5 ? atoi(argv[5]) : -1;

    ee_thread_status_t status;
    const int me = GetThreadId();
    ReferThreadStatus(me, &status);
    printf("watch: its thread is number %d, at priority %d from a first of %d\n", me,
           status.current_priority, status.initial_priority);
    printf("watch: its stack is in memory's last megabyte %d, and the program's own memory "
           "starts at 0x100000 %d\n",
           stack > (u32)GetMemorySize() - 0x100000 && stack < (u32)GetMemorySize(),
           (u32)main >= 0x100000 && (u32)main < 0x200000);

    printf("watch: of the words the first left, the one under the programs is still there %d, "
           "the one above them %d, the scratchpad's %d\n",
           *(volatile u32*)0x000F0000 == 0x1A7AB001, *(volatile u32*)0x01800000 == 0x1A7AB002,
           *(volatile u32*)0x70000000 == 0x1A7AB003);

    ee_sema_t sema;
    printf("watch: the first program's semaphore is still there %d, and its thread's status is "
           "%d\n",
           ReferSemaStatus(semaphore, &sema) == semaphore && sema.option == 0x1A7AB,
           (ReferThreadStatus(dormant, &status), status.status));

    SifInitRpc(0);
    SifLoadFileInit();
    printf("watch: the first program's server is found %d\n", found());
    const int again = SifLoadModule("host:served.irx", 0, NULL);
    printf("watch: the module loaded again %d, with the number it had before %d, and its server "
           "is found %d\n",
           again > 0, again == module, found());
    printf("watch: all finished\n");
    SleepThread();
    return 0;
}
