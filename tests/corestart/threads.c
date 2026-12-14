// What a module in THREADMAN's place finds of the interrupt manager's calls that only a
// thread manager makes (docs/iop/corestart.md): the two functions it gives for switching
// threads as an interrupt ends, and the call that runs a function in kernel mode. It's
// started by Sony's start from an image, where a game's THREADMAN is, with no thread
// manager there. It prints on the emulator's port for the IOP's console.
//
// What an interrupt keeps is this module's own registers, which hold marks while it waits,
// so the whole of it is printed.

#include <intrman.h>
#include <irx.h>

IRX_ID("Tabula_threads_watch", 1, 1);

extern unsigned wait_marked(volatile int* until);
extern unsigned invoke_marked(void* function);
extern unsigned plain_syscall(unsigned a, unsigned b, unsigned c, unsigned d);
extern char syscall_at[];
extern unsigned syscall_stack;
extern char wait_loop[], wait_loop_end[], elsewhere[];

static void put(char c) { *(volatile unsigned char*)0xBF802023 = (unsigned char)c; }

static void say(const char* text) {
    while (*text) {
        put(*text++);
    }
}

static void hex(unsigned value) {
    for (int shift = 28; shift >= 0; shift -= 4) {
        put("0123456789abcdef"[(value >> shift) & 15]);
    }
}

static void value(const char* name, unsigned word) {
    say(name);
    hex(word);
}

static unsigned status(void) {
    unsigned word;
    __asm__ volatile("mfc0 %0, $12\nnop" : "=r"(word));
    return word;
}

static unsigned stack(void) {
    unsigned word;
    __asm__ volatile("move %0, $sp" : "=r"(word));
    return word;
}

static volatile int rings, done, phase, invoking;
static int asked, switched;
static unsigned copy[64];

static int ring(void* word) { // The timer's handler
    ++rings;
    if (rings <= 2 || phase) {
        value("watch: handler with ", (unsigned)word);
        value(" in-interrupt ", QueryIntrContext());
        value(" on-the-interrupts-stack ", QueryIntrStack((void*)stack()));
        value(" status ", status());
        put('\n');
    }
    if (phase == 0 && rings == 2) {
        done = 1;
    }
    if (phase == 1 && rings == 2) {
        done = 1;
    }
    if (phase == 2 && rings == 2) {
        phase = 3; // The next switch goes elsewhere
    }
    return 1;
}

static int preempt(unsigned a0, unsigned a1, unsigned a2, unsigned a3) {
    ++asked;
    value("watch: should-switch asked with ", a0);
    value(" ", a1);
    value(" in-interrupt ", QueryIntrContext());
    value(" status ", status());
    value(" kept's-first-word ", *(unsigned*)a0);
    say(phase >= 2 || invoking == 2 ? " answers 1\n" : " answers 0\n");
    return phase >= 2 || invoking == 2;
}

static unsigned* context(unsigned* kept, unsigned a1, unsigned a2, unsigned a3) {
    ++switched;
    value("watch: new-context asked with ", (unsigned)kept);
    value(" ", a1);
    value(" in-interrupt ", QueryIntrContext());
    value(" on-the-interrupts-stack ", QueryIntrStack(kept));
    put('\n');
    if (invoking == 3) { // Asked by a plain system call: what's kept then
        value("watch: kept by the system call: first-word ", kept[0]);
        value(" status ", kept[34]);
        value(" on-the-interrupts-stack ", QueryIntrStack(kept));
        value(" below-the-caller's-stack-by ", syscall_stack - (unsigned)kept);
        value(" words-36-and-37 ", kept[36]);
        value(" ", kept[37]);
        // What the two answer registers' words hold, and where the four arguments' marks went
        value(" words-2-and-3 ", kept[2]);
        value(" ", kept[3]);
        for (unsigned i = 0; i < 38; ++i) {
            if (kept[i] >= 0xA0A0A0A0 && kept[i] <= 0xA3A3A3A3 && (kept[i] & 0xFF) == kept[i] >> 24) {
                value(" argument-mark ", kept[i] & 0xF);
                value(" in-word ", i);
            }
        }
        say(kept[16] == 0x7E5700C0 ? " register-16's mark is there" : " register-16's mark isn't there");
        say(kept[35] == (unsigned)syscall_at ? " goes-back-to the instruction itself\n"
            : kept[35] == (unsigned)syscall_at + 4 ? " goes-back-to the instruction after\n" : " goes-back-to elsewhere\n");
        return kept;
    }
    if (invoking) { // Asked as a call in kernel mode ends: what's kept then
        value("watch: kept by the call: first-word ", kept[0]);
        value(" status ", kept[34]);
        value(" on-the-interrupts-stack ", QueryIntrStack(kept));
        say(kept[16] == 0x7E5700B0 ? " register-16's mark is there" : " register-16's mark isn't there");
        say(kept[2] == 0x1234 ? " the function's answer is there\n" : " the function's answer isn't there\n");
        return kept;
    }
    if (switched == 1) { // What was kept, whole: where each mark is says what's where
        for (int i = 0; i < 48; ++i) {
            say("watch: kept-word-");
            put((char)('0' + i / 10));
            put((char)('0' + i % 10));
            put(' ');
            const unsigned word = kept[i];
            if ((word & 0xFFFFFF00) == 0x7E570000) {
                value("mark ", word & 0xFF);
            } else if (word >= (unsigned)wait_loop && word < (unsigned)wait_loop_end) {
                say("where it waited");
            } else {
                hex(word);
            }
            put('\n');
        }
    }
    if (phase == 3) { // A copy with $s0's mark changed and the place moved: is that resumed?
        int changed = 0;
        for (int i = 0; i < 48; ++i) {
            copy[i] = kept[i];
            if (kept[i] == 0x7E570010) {
                copy[i] = 0x7E5700AA;
                ++changed;
            } else if (kept[i] >= (unsigned)wait_loop && kept[i] < (unsigned)wait_loop_end) {
                copy[i] = (unsigned)elsewhere;
                ++changed;
            }
        }
        phase = 4;
        value("watch: new-context answers a copy with words changed ", changed);
        put('\n');
        return copy;
    }
    return kept;
}

static unsigned outer_stack;

static int in_kernel(int a, int b, int c) {
    value("watch: invoked with ", a);
    value(" ", b);
    value(" ", c);
    value(" status ", status());
    value(" in-interrupt ", QueryIntrContext());
    value(" on-the-interrupts-stack ", QueryIntrStack((void*)stack()));
    value(" stack-below-the-caller's-by ", outer_stack - stack());
    put('\n');
    return 0x1234;
}

static void timer(void) { // Timer 0, to ring about a thousand times a second
    *(volatile unsigned*)0xBF801104 = 0;
    *(volatile unsigned*)0xBF801108 = 0x9000;
    *(volatile unsigned*)0xBF801100 = 0;
    *(volatile unsigned*)0xBF801104 = 0x58;
}

static void wait(const char* what) {
    rings = 0;
    done = 0;
    asked = 0;
    const unsigned answer = wait_marked(&done);
    say("watch: waited ");
    say(what);
    value(": the wait answered ", answer);
    value(" should-switch asked ", asked);
    put('\n');
}

int _start(int argc, char* argv[]) {
    say("watch: in THREADMAN's place\n");
    value("watch: status ", status());
    value(" in-interrupt ", QueryIntrContext());
    value(" on-the-interrupts-stack ", QueryIntrStack((void*)stack()));
    put('\n');
    outer_stack = stack();
    value("watch: invoke-in-kernel-mode answered ", CpuInvokeInKmode(in_kernel, 1, 2, 3));
    value(" status after ", status());
    put('\n');

    value("watch: register-handler ", RegisterIntrHandler(4, 1, ring, (void*)0x77));
    value(" enable ", EnableIntr(4));
    value(" interrupts-on ", CpuEnableIntr());
    put('\n');
    timer();
    wait("with neither function given");

    SetShouldPreemptCb(preempt);
    SetNewCtxCb(context);
    say("watch: both functions given\n");
    phase = 1;
    wait("answering not to switch");
    // The call in kernel mode again, now that the two functions are given: is a switch
    // asked as it ends? First answering no, then yes, with a mark in register 16.
    for (invoking = 1; invoking <= 2; ++invoking) {
        asked = 0;
        switched = 0;
        *(volatile unsigned*)0xBF801104 = 0; // No ring meanwhile
        outer_stack = stack();
        const unsigned answered = invoke_marked(in_kernel);
        value("watch: invoked with both given: answered ", answered);
        value(" should-switch asked ", asked);
        value(" new-context asked ", switched);
        put('\n');
    }
    // A plain system call instruction, with a mark in register 16: is a switch asked then?
    invoking = 3;
    asked = 0;
    switched = 0;
    const unsigned back = plain_syscall(0xA0A0A0A0, 0xA1A1A1A1, 0xA2A2A2A2, 0xA3A3A3A3);
    value("watch: a plain system call: came back with ", back);
    value(" should-switch asked ", asked);
    value(" new-context asked ", switched);
    put('\n');
    // The third argument goes to word 36, where what an interrupt kept has a 1. Whether
    // it's the interrupts' switch as it is when what's kept is gone on with: with
    // interrupts on and a 0 there, and with them suspended and a 1 there.
    int state = 0;
    plain_syscall(0xA0A0A0A0, 0xA1A1A1A1, 0, 0xA3A3A3A3);
    int result = CpuSuspendIntr(&state);
    value("watch: asked with interrupts on and a third argument of 0: suspending after returns ", (unsigned)result);
    value(" state ", (unsigned)state);
    put('\n');
    CpuResumeIntr(1);
    CpuSuspendIntr(&state);
    plain_syscall(0xA0A0A0A0, 0xA1A1A1A1, 1, 0xA3A3A3A3);
    result = CpuSuspendIntr(&state);
    value("watch: asked with interrupts suspended and a third argument of 1: suspending after returns ", (unsigned)result);
    value(" state ", (unsigned)state);
    put('\n');
    CpuResumeIntr(1);
    invoking = 0;
    timer();
    phase = 2;
    switched = 0;
    done = 0;
    rings = 0;
    asked = 0;
    const unsigned answer = wait_marked(&done); // Ends by being resumed elsewhere
    value("watch: waited answering to switch: the wait answered ", answer);
    value(" new-context asked ", switched);
    put('\n');
    *(volatile unsigned*)0xBF801104 = 0;
    say("watch: finished\n");
    return 1;
}
