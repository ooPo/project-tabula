// What Sony's IOP does with message boxes, and with a thread that's ended or let go of its
// wait from outside, seen in the emulator: watched, not measured (docs/design.md). They're
// what the network's modules ask for that no game of the census had (docs/history/monitor.md): the
// stack keeps its messages in boxes and ends a wait on one from an alarm.

#include <loadcore.h>
#include <stdio.h>
#include <thbase.h>
#include <thmsgbx.h>
#include <thsemap.h>

struct Message {
    iop_message_t header;
    int what;
};

static int box, sema, from_handler_returns, mine;
static struct Message late = {{0, 0}, 99};

static int make(void (*function)(void*), int priority) {
    iop_thread_t thread = {TH_C, 0, function, 0x1000, priority};
    return CreateThread(&thread);
}

static int status_of(int thread) {
    iop_thread_info_t info;
    const int result = ReferThreadStatus(thread, &info);
    return result < 0 ? result : info.status * 100 + info.waitType;
}

static void receives(void* arg) {
    void* got = 0;
    const int result = ReceiveMbx(&got, box);
    printf("watch: waiter-%d's receive-returns %d with %d\n", (int)arg, result,
           result == 0 && got ? ((struct Message*)got)->what : -1);
}

static void sleeps(void* arg) {
    printf("watch: the sleeper's sleep-returns %d\n", SleepThread());
}

static void takes(void* arg) {
    printf("watch: the taker's wait-returns %d\n", WaitSema(sema));
}

static void delays(void* arg) {
    printf("watch: the delayer's delay-returns %d\n", DelayThread(2000000));
}

static void ends_itself(void* arg) {
    printf("watch: a thread ends and deletes itself\n");
    const int result = ExitDeleteThread();
    printf("watch: which returned, with %d\n", result);
}

static unsigned int lets_go(void* thread) { // An alarm's function: from an interrupt
    from_handler_returns = iReleaseWaitThread((int)thread);
    return 0;
}

static unsigned int sends(void* given) {
    from_handler_returns = iSendMbx(box, &late);
    return 0;
}

static void after(unsigned int (*function)(void*), void* given) {
    iop_sys_clock_t time;
    USec2SysClock(3000, &time);
    from_handler_returns = 0x1234;
    SetAlarm(&time, function, given);
    DelayThread(20000);
}

static void clock(unsigned int low, unsigned int high) {
    iop_sys_clock_t time = {low, high};
    u32 seconds = 0x1234, micro = 0x1234;
    SysClock2USec(&time, &seconds, &micro);
    printf("watch: a clock of %u and %u is %u s and %u us\n", high, low, (unsigned)seconds, (unsigned)micro);
}

int _start(int argc, char* argv[]) {
    iop_thread_info_t info;
    static struct Message one = {{0, 0}, 1}, two = {{0, 0}, 2}, three = {{0, 0}, 3};
    void* got;
    int result, a, b;

    mine = GetThreadId();
    ReferThreadStatus(0, &info);
    const int priority = info.currentPriority;

    // --- A box with nobody waiting
    iop_mbx_t plain = {0, 0};
    box = CreateMbx(&plain);
    const int second_box = CreateMbx(&plain);
    printf("watch: create-returns-a-number-above-0 %d, and a second is another %d\n", box > 0, second_box != box);
    iop_mbx_t odd = {0x100, 0};
    printf("watch: create-with-an-attribute-it-hasn't %d\n", CreateMbx(&odd));
    got = (void*)0x5150;
    result = PollMbx(&got, box);
    printf("watch: poll-of-an-empty-box %d, and what it was to fill is left %d\n", result, got == (void*)0x5150);
    printf("watch: send-returns %d %d %d\n", SendMbx(box, &one), SendMbx(box, &two), SendMbx(box, &three));
    for (a = 0; a < 4; ++a) {
        got = 0;
        result = PollMbx(&got, box);
        printf("watch: poll-returns %d with %d\n", result, result == 0 && got ? ((struct Message*)got)->what : -1);
    }
    printf("watch: send-to-no-box %d, poll-of-no-box %d, receive-of-no-box %d, delete-of-no-box %d\n",
           SendMbx(0x7777, &one), PollMbx(&got, 0x7777), ReceiveMbx(&got, 0x7777), DeleteMbx(0x7777));
    SendMbx(box, &two);
    got = 0;
    result = ReceiveMbx(&got, box);
    printf("watch: receive-with-one-there %d with %d\n", result, got ? ((struct Message*)got)->what : -1);

    // --- Messages by their priority
    iop_mbx_t by_priority = {MBA_MSPRI, 0};
    const int sorted = CreateMbx(&by_priority);
    one.header.priority = 5;
    two.header.priority = 1;
    three.header.priority = 5;
    SendMbx(sorted, &one);
    SendMbx(sorted, &two);
    SendMbx(sorted, &three);
    printf("watch: a box that sorts its messages gives");
    for (a = 0; a < 3; ++a) {
        got = 0;
        PollMbx(&got, sorted);
        printf(" %d", got ? ((struct Message*)got)->what : -1);
    }
    printf("\n");
    printf("watch: delete-returns %d, and again %d\n", DeleteMbx(sorted), DeleteMbx(sorted));

    // --- Threads waiting on a box
    a = make(receives, priority - 1);
    b = make(receives, priority - 2);
    StartThread(a, (void*)1);
    StartThread(b, (void*)2);
    printf("watch: a waiter's status and wait %d\n", status_of(a));
    printf("watch: send-with-two-waiting\n");
    SendMbx(box, &one);
    printf("watch: send-again\n");
    SendMbx(box, &two);
    DeleteThread(a);
    DeleteThread(b);

    iop_mbx_t by_thread = {MBA_THPRI, 0};
    const int ranked = CreateMbx(&by_thread);
    const int kept = box;
    box = ranked;
    a = make(receives, priority - 1);
    b = make(receives, priority - 2);
    StartThread(a, (void*)1);
    StartThread(b, (void*)2);
    printf("watch: send-to-a-box-that-ranks-its-waiters\n");
    SendMbx(box, &one);
    printf("watch: send-again\n");
    SendMbx(box, &two);
    DeleteThread(a);
    DeleteThread(b);
    box = kept;

    a = make(receives, priority - 1);
    StartThread(a, (void*)3);
    after(sends, 0);
    printf("watch: send-from-an-alarm returned %d\n", from_handler_returns);
    DeleteThread(a);

    a = make(receives, priority - 1);
    StartThread(a, (void*)4);
    printf("watch: delete-a-box-with-a-waiter\n");
    result = DeleteMbx(box);
    printf("watch: which returns %d\n", result);
    DeleteThread(a);
    box = second_box;

    // --- A wait ended from outside
    a = make(receives, priority - 1);
    StartThread(a, (void*)5);
    printf("watch: release-a-box's-waiter\n");
    result = ReleaseWaitThread(a);
    printf("watch: which returns %d, and its status is %d\n", result, status_of(a));
    printf("watch: release-one-not-waiting %d, release-oneself %d, release-none %d\n", ReleaseWaitThread(a),
           ReleaseWaitThread(mine), ReleaseWaitThread(0x7777));
    DeleteThread(a);

    a = make(receives, priority - 1);
    StartThread(a, (void*)6);
    after(lets_go, (void*)a);
    printf("watch: release-from-an-alarm returned %d\n", from_handler_returns);
    DeleteThread(a);

    a = make(sleeps, priority - 1);
    StartThread(a, 0);
    after(lets_go, (void*)a);
    printf("watch: release-of-a-sleeper-from-an-alarm returned %d\n", from_handler_returns);
    DeleteThread(a);

    iop_sema_t counted = {0, 0, 0, 1};
    sema = CreateSema(&counted);
    a = make(takes, priority - 1);
    StartThread(a, 0);
    printf("watch: release-of-a-semaphore's-waiter %d\n", ReleaseWaitThread(a));
    DeleteThread(a);

    a = make(delays, priority - 1);
    StartThread(a, 0);
    printf("watch: release-of-one-delayed %d\n", ReleaseWaitThread(a));
    DeleteThread(a);

    // --- A thread ended from outside, and one that ends and deletes itself
    a = make(receives, priority - 1);
    StartThread(a, (void*)7);
    printf("watch: terminate-a-box's-waiter %d, and its status is %d\n", TerminateThread(a), status_of(a));
    printf("watch: terminate-it-again %d, terminate-oneself %d, terminate-none %d\n", TerminateThread(a),
           TerminateThread(mine), TerminateThread(0x7777));
    printf("watch: start-it-again %d\n", StartThread(a, (void*)8));
    SendMbx(box, &three);
    printf("watch: delete-it %d\n", DeleteThread(a));

    a = make(takes, priority - 1);
    StartThread(a, 0);
    printf("watch: terminate-a-semaphore's-waiter %d\n", TerminateThread(a));
    printf("watch: delete-the-semaphore-after %d\n", DeleteSema(sema));
    DeleteThread(a);

    // Not asked: TerminateThread of a thread that's ready and hasn't run. Under BIOS 1.10 it
    // returned 0 and the thread read as dormant, and after the module's start had returned
    // the IOP answered nothing more (docs/discoveries.md).

    a = make(ends_itself, priority - 1);
    StartThread(a, 0);
    printf("watch: its status afterwards %d, and deleting it %d\n", status_of(a), DeleteThread(a));
    b = make(ends_itself, priority - 1);
    printf("watch: the next thread made has its number again %d\n", a == b);
    DeleteThread(b);

    // --- The clock as seconds and microseconds
    clock(0, 0);
    clock(36864, 0);
    clock(36864000, 0);
    clock(36863999, 0);
    clock(1, 0);
    clock(37, 0);
    clock(0xFFFFFFFF, 0);
    clock(0, 1);
    clock(0x12345678, 0x9A);
    clock(0xFFFFFFFF, 0xFFFF); // About 242 years. The whole 64 bits gave seconds that no plain division does
    printf("watch: module finished\n");
    return 1;
}
