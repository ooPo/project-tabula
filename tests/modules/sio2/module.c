// What Sony's SIO2MAN does with a transfer to the pads' port, seen in the emulator: watched,
// not measured (docs/design.md). What the pad itself answers is the emulator's pad, which
// Project Emotion holds to a console's; what's asked here is the driver's part: what it
// takes, what it gives back, and who waits for whom. The port's settings are the ones
// Project Emotion measured a console's pad driver to use.

#include <loadcore.h>
#include <sio2man.h>
#include <stdio.h>
#include <sysclib.h>
#include <thbase.h>

enum { SETTING_1 = 0xFFC00505, SETTING_2 = 0x00020014 };

static sio2_transfer_data_t transfer;
static u8 out[64], in[64];

// One transfer of up to two commands, each `length` bytes to a port and as many back.
static void send(const char* what, int first_port, int second_port, u32 length) {
    memset(&transfer, 0, sizeof transfer);
    memset(in, 0xEE, sizeof in);
    for (int p = 0; p < 4; ++p) {
        transfer.port_ctrl1[p] = SETTING_1;
        transfer.port_ctrl2[p] = SETTING_2;
    }
    u32 total = 0;
    const int ports[2] = {first_port, second_port};
    for (int i = 0; i < 2 && ports[i] >= 0; ++i) {
        transfer.regdata[i] = (u32)ports[i] | 0x40 | (length << 8) | (length << 18);
        memset(out + total, 0, length);
        out[total] = 0x01; // A pad, asked for its buttons
        out[total + 1] = 0x42;
        total += length;
    }
    transfer.in_size = total; // SIO2MAN's `in` goes to the device, and `out` comes back
    transfer.out_size = total;
    transfer.in = out;
    transfer.out = in;
    sio2_pad_transfer_init();
    const int result = sio2_transfer(&transfer);
    printf("watch: %s: returned %d, status %08x %08x %08x\n", what, result,
           (unsigned)transfer.stat6c, (unsigned)transfer.stat70, (unsigned)transfer.stat74);
    printf("watch: %s: back", what);
    for (u32 i = 0; i < total + 2; ++i) { // Two past the end, to see they're left alone
        printf(" %02x", in[i]);
    }
    printf("\n");
}

// A transfer by DMA, as a memory card's driver makes them: `count` commands of five bytes to
// port 0, each at the start of a block of `words` words, and the replies back in blocks of
// the same size. Nothing goes by the port's own bytes.
static u8 blocks_out[288] __attribute__((aligned(16))), blocks_in[296] __attribute__((aligned(16)));

static void send_blocks(const char* what, int words, int count) {
    memset(&transfer, 0, sizeof transfer);
    memset(blocks_out, 0, sizeof blocks_out);
    memset(blocks_in, 0xEE, sizeof blocks_in);
    for (int p = 0; p < 4; ++p) {
        transfer.port_ctrl1[p] = SETTING_1;
        transfer.port_ctrl2[p] = SETTING_2;
    }
    for (int i = 0; i < count; ++i) {
        transfer.regdata[i] = 0x40 | (5 << 8) | (5 << 18);
        blocks_out[i * words * 4] = 0x01;
        blocks_out[i * words * 4 + 1] = 0x42;
    }
    transfer.in_dma.addr = blocks_out;
    transfer.in_dma.size = words;
    transfer.in_dma.count = count;
    transfer.out_dma.addr = blocks_in;
    transfer.out_dma.size = words;
    transfer.out_dma.count = count;
    sio2_pad_transfer_init();
    const int result = sio2_transfer(&transfer);
    printf("watch: %s: returned %d, status %08x %08x %08x\n", what, result,
           (unsigned)transfer.stat6c, (unsigned)transfer.stat70, (unsigned)transfer.stat74);
    for (int i = 0; i < count; ++i) {
        const u8* block = blocks_in + i * words * 4;
        printf("watch: %s: block %d came back %02x %02x %02x %02x %02x\n", what, i, block[0],
               block[1], block[2], block[3], block[4]);
    }
    const u8* past = blocks_in + count * words * 4;
    printf("watch: %s: past the blocks %02x %02x\n", what, past[0], past[1]);
}

static void say_registers(const char* when) {
    printf("watch: %s: control %08x, port 0's settings %08x %08x, port 1's %08x %08x\n", when,
           (unsigned)sio2_ctrl_get(), (unsigned)sio2_portN_ctrl1_get(0),
           (unsigned)sio2_portN_ctrl2_get(0), (unsigned)sio2_portN_ctrl1_get(1),
           (unsigned)sio2_portN_ctrl2_get(1));
    printf("watch: %s: commands %08x %08x %08x, status %08x %08x %08x, interrupt's %08x\n", when,
           (unsigned)sio2_regN_get(0), (unsigned)sio2_regN_get(1), (unsigned)sio2_regN_get(2),
           (unsigned)sio2_stat6c_get(), (unsigned)sio2_stat70_get(), (unsigned)sio2_stat74_get(),
           (unsigned)sio2_stat_get());
}

static int starter;

// A second thread, above the first, that asks for the port while the first has it.
static void second(void* arg) {
    (void)arg;
    printf("watch: the second thread asks for the port\n");
    sio2_pad_transfer_init();
    printf("watch: the second thread has the port\n");
    static sio2_transfer_data_t its;
    static u8 its_out[8] = {0x01, 0x42}, its_in[8];
    memset(&its, 0, sizeof its);
    for (int p = 0; p < 4; ++p) {
        its.port_ctrl1[p] = SETTING_1;
        its.port_ctrl2[p] = SETTING_2;
    }
    its.regdata[0] = 0x40 | (5 << 8) | (5 << 18);
    its.in_size = its.out_size = 5;
    its.in = its_out;
    its.out = its_in;
    sio2_transfer(&its);
    printf("watch: the second thread's transfer is done, back %02x %02x %02x\n", its_in[0],
           its_in[1], its_in[2]);
    WakeupThread(starter);
}

// The same from other priorities, to see where the driver's own work sits among threads: a
// thread at `priority` takes the port and makes a transfer while one just above it waits for
// the port, and says which happened first, its own going on or the other's getting the port.
static int events, went_on, got_port;

static void rival(void* arg) {
    (void)arg;
    sio2_pad_transfer_init();
    got_port = ++events;
    static sio2_transfer_data_t its;
    static u8 its_out[8] = {0x01, 0x42}, its_in[8];
    memset(&its, 0, sizeof its);
    for (int p = 0; p < 4; ++p) {
        its.port_ctrl1[p] = SETTING_1;
        its.port_ctrl2[p] = SETTING_2;
    }
    its.regdata[0] = 0x40 | (5 << 8) | (5 << 18);
    its.in_size = its.out_size = 5;
    its.in = its_out;
    its.out = its_in;
    sio2_transfer(&its);
}

static void ranked(void* arg) {
    const int priority = (int)arg;
    static sio2_transfer_data_t its;
    static u8 its_out[8] = {0x01, 0x42}, its_in[8];
    iop_thread_t above = {TH_C, 0, rival, 0x800, priority - 1};
    events = went_on = got_port = 0;
    sio2_pad_transfer_init();
    StartThread(CreateThread(&above), 0);
    memset(&its, 0, sizeof its);
    for (int p = 0; p < 4; ++p) {
        its.port_ctrl1[p] = SETTING_1;
        its.port_ctrl2[p] = SETTING_2;
    }
    its.regdata[0] = 0x40 | (5 << 8) | (5 << 18);
    its.in_size = its.out_size = 5;
    its.in = its_out;
    its.out = its_in;
    sio2_transfer(&its);
    went_on = ++events;
    printf("watch: at priority %d, the thread went on before the one above it had the port: "
           "%d\n",
           priority, got_port == 0 || went_on < got_port);
    WakeupThread(starter);
}

int _start(int argc, char* argv[]) {
    (void)argc;
    (void)argv;
    say_registers("before any");
    send("five bytes to port 0", 0, -1, 5);
    say_registers("after one");
    send("five bytes to port 1, where nothing is", 1, -1, 5);
    send("twenty-one bytes to port 0", 0, -1, 21);
    send("both ports in one", 0, 1, 5);
    say_registers("after both");
    send("three bytes to port 0", 0, -1, 3);
    send_blocks("by DMA, one block of 8 words", 8, 1);
    send_blocks("by DMA, three blocks of 8 words", 8, 3);
    send_blocks("by DMA, two blocks of 36 words", 36, 2);
    say_registers("after those by DMA");
    send("five bytes to port 0 again", 0, -1, 5);

    // Who waits for whom: this thread takes the port, a thread above it asks, and this one
    // goes on only because that one can't.
    iop_thread_info_t info;
    ReferThreadStatus(0, &info);
    iop_thread_t above = {TH_C, 0, second, 0x1000, info.currentPriority - 1};
    const int thread = CreateThread(&above);
    starter = GetThreadId();
    sio2_pad_transfer_init();
    printf("watch: the first thread has the port\n");
    StartThread(thread, 0);
    ReferThreadStatus(thread, &info);
    // What kind of wait it's in is the driver's own business, and isn't said: Sony's was
    // seen to be 4, an event flag's.
    printf("watch: the first thread goes on; the second is in state %d\n", info.status);
    memset(&transfer, 0, sizeof transfer);
    for (int p = 0; p < 4; ++p) {
        transfer.port_ctrl1[p] = SETTING_1;
        transfer.port_ctrl2[p] = SETTING_2;
    }
    transfer.regdata[0] = 0x40 | (5 << 8) | (5 << 18);
    transfer.in_size = transfer.out_size = 5;
    out[0] = 0x01;
    out[1] = 0x42;
    transfer.in = out;
    transfer.out = in;
    sio2_transfer(&transfer);
    printf("watch: the first thread's transfer is done\n");
    SleepThread(); // Until the second has had its turn
    printf("watch: the first thread goes on again\n");

    static const int priorities[] = {9, 10, 11, 12, 40, 120};
    for (unsigned i = 0; i < sizeof priorities / sizeof priorities[0]; ++i) {
        iop_thread_t thread = {TH_C, 0, ranked, 0x800, priorities[i]};
        StartThread(CreateThread(&thread), (void*)priorities[i]);
        SleepThread();
    }
    printf("watch: start returns\n");
    return MODULE_RESIDENT_END;
}
