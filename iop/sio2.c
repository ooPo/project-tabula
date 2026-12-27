// The driver of SIO2, the port the pads and the memory cards are on: Tabula's own, built
// into the core, under the name and the numbers of Sony's SIO2MAN (PS2SDK's public
// sio2man.h). docs/iop/sio2man.md has what was watched of Sony's, which this does: what it
// writes to the port's registers and in what order, what it gives back, and who waits for
// whom.
//
// It carries bytes and nothing more. What the bytes mean is the business of whoever sends
// them, and nothing here is a memory card's or MagicGate's.
//
// A transfer is made by a thread of the driver's own, at priority 10, as Sony's was seen to
// rank: the thread that asks waits for it, and a thread waiting for the port gets it when
// the driver's thread goes on after that.

#include "core.h"

#define SIO2(offset) REGISTER(0xBF808200 + (offset))
#define SIO2_BYTE(offset) (*(volatile u8*)(0xBF808200 + (offset)))
// The port's two DMA channels, 11 out to the device and 12 back from it: where, the blocks,
// and how, at 0, 4 and 8
#define CHANNEL(which, offset) REGISTER(0xBF801540 + (which) * 0x10 + (offset))
#define FROM_MEMORY 0x00000201u // In blocks, from memory: what Sony's writes for channel 11
#define TO_MEMORY 0x40000200u   // And for channel 12
#define CHANNEL_GO 0x01000000u
enum { CHANNEL_OUT, CHANNEL_IN };
enum {
    COMMAND = 0x00,   // 16 of them: a port, and the lengths out and in
    SETTING_1 = 0x40, // And SETTING_2 at 0x44, for each of 4 ports, 8 apart
    BYTES_OUT = 0x60,
    BYTES_IN = 0x64,
    CONTROL = 0x68,
    STATUS_1 = 0x6C,
    STATUS_2 = 0x70,
    STATUS_3 = 0x74,
    INTERRUPT = 0x80,

    CONTROL_AT_REST = 0x3BC, // What Sony's leaves there, written when it starts
    CONTROL_CLEAR = 0x00C,
    CONTROL_GO = 0x001,
    PRIORITY = 10,
};

static s32 driver;   // The thread that makes transfers
static s32 started;
static volatile s32 taken; // The port is somebody's
static s32 waiting[16];
static u32 waiting_count;
static struct Transfer* volatile asked;
static s32 asker;
static volatile u32 answered;

void sio2_interrupt(void) {
    SIO2(INTERRUPT) = SIO2(INTERRUPT); // Put down by writing back what's up
    answered = 1;
    core_wake(driver);
}

// One of the port's two DMA channels, set going as Sony's was watched to: where, the
// blocks' size and count, how, and then the same with the bit that starts it.
static void start_channel(u32 channel, const struct Blocks* blocks, u32 how) {
    CHANNEL(channel, 0) = (u32)blocks->at;
    CHANNEL(channel, 4) = blocks->count << 16 | blocks->words;
    CHANNEL(channel, 8) = how;
    CHANNEL(channel, 8) = CHANNEL(channel, 8) | CHANNEL_GO;
}

static void make(struct Transfer* transfer) {
    SIO2(CONTROL) = SIO2(CONTROL) | CONTROL_CLEAR;
    for (u32 port = 0; port < 4; ++port) {
        SIO2(SETTING_1 + port * 8) = transfer->setting_1[port];
        SIO2(SETTING_1 + 4 + port * 8) = transfer->setting_2[port];
    }
    for (u32 i = 0; i < 16; ++i) {
        SIO2(COMMAND + i * 4) = transfer->commands[i];
    }
    for (u32 i = 0; i < transfer->out_size; ++i) {
        SIO2_BYTE(BYTES_OUT) = transfer->out[i];
    }
    if (transfer->out_blocks.at) {
        start_channel(CHANNEL_OUT, &transfer->out_blocks, FROM_MEMORY);
    }
    if (transfer->in_blocks.at) {
        start_channel(CHANNEL_IN, &transfer->in_blocks, TO_MEMORY);
    }
    answered = 0;
    SIO2(CONTROL) = SIO2(CONTROL) | CONTROL_GO;
    while (!answered) {
        core_wait();
    }
    transfer->status_1 = SIO2(STATUS_1);
    transfer->status_2 = SIO2(STATUS_2);
    transfer->status_3 = SIO2(STATUS_3);
    for (u32 i = 0; i < transfer->in_size; ++i) {
        transfer->in[i] = SIO2_BYTE(BYTES_IN);
    }
}

static void drive(void) {
    for (;;) {
        while (!asked) {
            core_wait();
        }
        make(asked);
        asked = 0;
        core_wake(asker); // Which goes on now, if it's above this thread
        const u32 status = interrupts_off();
        taken = 0;
        const u32 count = waiting_count;
        waiting_count = 0;
        interrupts_back(status);
        for (u32 i = 0; i < count; ++i) {
            core_wake(waiting[i]);
        }
    }
}

// Takes the port for a transfer, waiting while another thread has it.
void lib_sio2_take(void) {
    start_sio2();
    u32 status = interrupts_off();
    while (taken) {
        if (waiting_count == sizeof waiting / sizeof waiting[0]) {
            stop("more threads waiting for SIO2 than there's room for");
        }
        waiting[waiting_count++] = lib_thread_id();
        interrupts_back(status);
        core_wait();
        status = interrupts_off();
    }
    taken = 1;
    interrupts_back(status);
}

s32 lib_sio2_transfer(struct Transfer* transfer) {
    start_sio2();
    asker = lib_thread_id();
    asked = transfer;
    core_wake(driver);
    // One wake comes for it, the driver's when the transfer is made; another thread may
    // have the port and be asking by the time this one runs again
    core_wait();
    return 1;
}

// The registers, read as they stand.
u32 lib_sio2_control(void) { return SIO2(CONTROL); }
u32 lib_sio2_status_1(void) { return SIO2(STATUS_1); }
u32 lib_sio2_status_2(void) { return SIO2(STATUS_2); }
u32 lib_sio2_status_3(void) { return SIO2(STATUS_3); }
u32 lib_sio2_interrupt(void) { return SIO2(INTERRUPT); }
u32 lib_sio2_setting_1(s32 port) { return SIO2(SETTING_1 + ((u32)port & 3) * 8); }
u32 lib_sio2_setting_2(s32 port) { return SIO2(SETTING_1 + 4 + ((u32)port & 3) * 8); }
u32 lib_sio2_command(s32 which) { return SIO2(COMMAND + ((u32)which & 15) * 4); }

// What loading the ROM's SIO2MAN comes to: the driver starts, once. Its calls are there
// whether it was loaded or not, and the first that needs it starts it.
static s32 handler(void* given) {
    (void)given;
    sio2_interrupt();
    return 1;
}

void start_sio2(void) {
    if (started) {
        return;
    }
    started = 1;
    extern const u32 sio2man_exports[];
    add_library(sio2man_exports); // There once the ROM's SIO2MAN is asked for, as Sony's is
    SIO2(CONTROL) = CONTROL_AT_REST;
    // The port's two DMA channels are let through, in the four steps Sony's was watched to take
    DPCR2 = DPCR2 & ~0x00040000u;
    DPCR2 = DPCR2 & ~0x00400000u;
    DPCR2 = DPCR2 | 0x00080000u;
    DPCR2 = DPCR2 | 0x00800000u;
    const struct Asked asked_thread = {0x02000000, 0, (u32)drive, 0x800, PRIORITY};
    driver = make_thread(&asked_thread, 0);
    if (driver < 0) {
        stop("no thread for SIO2");
    }
    lib_start_thread(driver, 0);
    lib_register_handler(17, 1, handler, 0);
    lib_enable_line(17);
}
