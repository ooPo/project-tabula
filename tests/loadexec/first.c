// The first half of the watch of LoadExecPS2: a program that leaves things behind, a module
// with a server on the IOP, a semaphore and a thread, and then asks the kernel to start
// second.c's program from host: in its place, with two arguments of its own and what it left
// told in three more. scripts/loadexec-test runs it in Project Emotion's emulator. Never on
// a console: there a LoadExecPS2 from host: was seen to need the console's button.
//
// With "missing" for the test's case (a file host:case holds the word), it asks for a
// program that isn't there instead, having left host:asked behind so that it knows if it's
// started a second time. With "thread", it's a second thread of its that asks.

#include <fcntl.h>
#include <kernel.h>
#include <loadfile.h>
#include <sifrpc.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

enum { SERVER = 0x7AB01A };

static void never_runs(void* argument) {
    (void)argument;
}

static char* arguments[5];

// Call 0x70 made by its number: it reads the picture's interrupt mask, and nothing of
// PS2SDK's own makes it.
static u32 call_0x70(void) {
    register u32 number asm("v1") = 0x70;
    register u32 answer asm("v0");
    __asm__ volatile("syscall" : "=r"(answer) : "r"(number) : "memory");
    return answer;
}

// At an address the build fixes, where second.c has the same function: if the kernel still
// has this one's address after the change of programs, the call finds the second's there.
__attribute__((section(".marked"), noinline)) u32 marked(void) {
    return 0x4D41524B;
}

static void asks(void* argument) {
    (void)argument;
    printf("watch: asking for the second program, from thread %d\n", GetThreadId());
    LoadExecPS2("host:second.elf", 5, arguments);
    printf("watch: LoadExecPS2 returned\n");
    printf("watch: all finished\n");
    SleepThread();
}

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

int main(int argc, char* argv[]) {
    static u8 stack[0x1000] __attribute__((aligned(16)));
    static u8 asking_stack[0x4000] __attribute__((aligned(16)));
    static char texts[3][16];
    char word[16] = {0};
    printf("watch: the first program starts with %d arguments, the first of them \"%s\"\n", argc,
           argc > 0 ? argv[0] : "");
    // A function of this program's given for a call's number: whether the next program still
    // finds it there is second.c's to say
    SetSyscall(0x70, marked);
    printf("watch: a function given for call 0x70 answers its mark %d\n", call_0x70() == 0x4D41524B);
    SifInitRpc(0);
    SifLoadFileInit();

    int file = open("host:case", O_RDONLY);
    if (file >= 0) {
        read(file, word, sizeof word - 1);
        close(file);
    }
    const int missing = strncmp(word, "missing", 7) == 0;
    const int by_thread = strncmp(word, "thread", 6) == 0;
    file = open("host:asked", O_RDONLY);
    if (file >= 0) {
        close(file);
        printf("watch: the first program was started again\n");
        printf("watch: all finished\n");
        SleepThread();
    }

    // "exit" and "execosd": the two calls that end a program for the console's own, KExit, 4,
    // and _ExecOSD, 0x7B, made by number with nothing for arguments
    if (strncmp(word, "exit", 4) == 0 || strncmp(word, "execosd", 7) == 0) {
        const int which = word[2] == 'i' ? 4 : 0x7B;
        printf("watch: asking to end, by call %d\n", which);
        {
            register int number __asm__("$3") = which;
            register int count __asm__("$4") = 0;
            register int given __asm__("$5") = 0;
            __asm__ volatile("syscall" : : "r"(number), "r"(count), "r"(given) : "$2", "memory");
        }
        printf("watch: the call returned\n");
        printf("watch: all finished\n");
        SleepThread();
    }

    // The link's numbered words the kernel keeps for a program's library: where the IOP takes
    // packets, and whether commands were started. And one no library uses, given a mark.
    SifSetReg(0x80000010, 0x1A7AB004);
    // And every word from 4 to 31 a mark of its own, for the second program to count
    for (int word = 4; word < 32; ++word) {
        if (word != 0x10) {
            SifSetReg(0x80000000 | word, 0x1A7AB100 + word);
        }
    }
    printf("watch: of the link's words, the IOP's address is kept %d, commands are marked "
           "started %d, and a word given a mark has it %d\n",
           SifGetReg(0x80000000) != 0, SifGetReg(0x80000002) != 0,
           SifGetReg(0x80000010) == 0x1A7AB004);

    const int module = SifLoadModule("host:served.irx", 0, NULL);
    printf("watch: the module loaded %d, and its server is found %d\n", module > 0, found());

    ee_sema_t sema = {0};
    sema.max_count = 1;
    sema.option = 0x1A7AB;
    const int semaphore = CreateSema(&sema);
    ee_thread_t thread = {0};
    thread.func = never_runs;
    thread.stack = stack;
    thread.stack_size = sizeof stack;
    thread.gp_reg = &_gp;
    thread.initial_priority = 70;
    const int dormant = CreateThread(&thread);
    ChangeThreadPriority(GetThreadId(), 64);

    sprintf(texts[0], "%d", semaphore);
    sprintf(texts[1], "%d", dormant);
    sprintf(texts[2], "%d", module);
    arguments[0] = "one";
    arguments[1] = "two words";
    arguments[2] = texts[0];
    arguments[3] = texts[1];
    arguments[4] = texts[2];
    // Words left in memory: under where programs are, above them, and in the scratchpad
    *(volatile u32*)0x000F0000 = 0x1A7AB001;
    *(volatile u32*)0x01800000 = 0x1A7AB002;
    *(volatile u32*)0x70000000 = 0x1A7AB003;
    if (by_thread) {
        thread.func = asks;
        thread.stack = asking_stack;
        thread.stack_size = sizeof asking_stack;
        thread.initial_priority = 30;
        StartThread(CreateThread(&thread), NULL);
        printf("watch: the asking thread let the first go on\n");
    } else if (missing) {
        file = open("host:asked", O_WRONLY | O_CREAT | O_TRUNC);
        close(file);
        printf("watch: asking for a program that isn't there\n");
        LoadExecPS2("host:nothing.elf", 5, arguments);
    } else {
        printf("watch: asking for the second program\n");
        LoadExecPS2("host:second.elf", 5, arguments);
    }
    printf("watch: LoadExecPS2 returned\n");
    printf("watch: all finished\n");
    SleepThread();
    return 0;
}
