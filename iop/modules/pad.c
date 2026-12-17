// The controllers, for Tabula's own first program (docs/osdsys.md): one remote call that
// says which buttons of a port's controller are down, or of either port's. It isn't the ROM's PADMAN, whose
// protocol games' libraries speak and which Tabula hasn't got: games bring their own. This
// is a file of Tabula's own in the ROM, OSDPAD, and a server with a number of its own.
//
// A controller is asked as any is, through the controllers' port (sio2man): command 0x42,
// five bytes each way, for a controller in the digital mode it starts in. The port's two
// settings are the ones the console's own modules were measured to leave for a controller
// (Project Emotion's scripts/iop-probe).

#define PIECE "OSDPAD"
#include "common.c"

struct Transfer { // sio2man's, as PS2SDK's public headers give it
    u32 status_1;
    u32 setting_1[4], setting_2[4];
    u32 status_2;
    u32 commands[16];
    u32 status_3;
    u32 out_size, in_size;
    const u8* out;
    u8* in;
    u32 out_block[3], in_block[3];
};
void lib_sio2_take(void);                         // sio2man's 23
s32 lib_sio2_transfer(struct Transfer* transfer); // sio2man's 25
struct Queue {
    u32 kept[6];
};
struct Served {
    u32 kept[18];
};
void lib_set_queue(struct Queue* queue, s32 thread); // sifcmd's 19
void lib_register_server(struct Served* server, u32 id, void* (*function)(s32, void*, s32), void* buffer,
                         void* end_function, void* end_buffer, struct Queue* queue); // sifcmd's 17
void lib_serve_queue(struct Queue* queue);                                           // sifcmd's 22
struct ThreadAsked {
    u32 attribute, option, function, stack_size, priority;
};
s32 lib_create_thread(const struct ThreadAsked* asked); // thbase's 4
s32 lib_start_thread(s32 number, u32 argument);         // thbase's 6
s32 lib_thread_id(void);                                // thbase's 20

enum {
    PAD_SERVICE = 0x7AB10001, // Tabula's own: no number of Sony's
    SETTING_1 = 0xFFC00505,
    SETTING_2 = 0x00020014,
    READ = 0x42,
    LENGTH = 5,
    THERE = 0x5A, // The third byte of a controller's reply
    NO_CONTROLLER = -1,
    EITHER = 2, // Asked for in a port's place: the buttons down on either port's controller
};

static struct Transfer transfer;
static u8 out[LENGTH], in[LENGTH];

// The buttons of a port's controller that are down, a bit each in the order the controller
// sends them: select, the two sticks' buttons, start, up, right, down, left, then L2, R2,
// L1, R1, triangle, circle, cross, square.
static s32 buttons(u32 port) {
    for (u32 i = 0; i < sizeof transfer / 4; ++i) {
        ((u32*)&transfer)[i] = 0;
    }
    for (u32 i = 0; i < LENGTH; ++i) {
        out[i] = in[i] = 0;
    }
    out[0] = 0x01;
    out[1] = READ;
    for (u32 each = 0; each < 4; ++each) {
        transfer.setting_1[each] = SETTING_1;
        transfer.setting_2[each] = SETTING_2;
    }
    transfer.commands[0] = port | 0x40 | LENGTH << 8 | LENGTH << 18;
    transfer.out_size = transfer.in_size = LENGTH;
    transfer.out = out;
    transfer.in = in;
    lib_sio2_take();
    lib_sio2_transfer(&transfer);
    if (in[2] != THERE) {
        return NO_CONTROLLER;
    }
    return (s32)(~(in[3] | (u32)in[4] << 8) & 0xFFFF); // A button that's down is sent as 0
}

static u32 pad_buffer[16];
static s32 pad_answer[4];

static void* pad_service(s32 number, void* buffer, s32 size) {
    (void)number, (void)size;
    const u32 port = ((const u32*)buffer)[0];
    if (port == EITHER) {
        const s32 first = buttons(0), second = buttons(1);
        pad_answer[0] = first < 0 ? second : second < 0 ? first : first | second;
    } else {
        pad_answer[0] = port <= 1 ? buttons(port) : NO_CONTROLLER;
    }
    return pad_answer;
}

static struct Queue queue;
static struct Served served;

static void serve(void) {
    lib_set_queue(&queue, lib_thread_id());
    lib_register_server(&served, PAD_SERVICE, pad_service, pad_buffer, 0, 0, &queue);
    lib_serve_queue(&queue);
}

s32 _start(void) {
    const struct ThreadAsked asked = {0x02000000, 0, (u32)serve, 0x1000, 40};
    const s32 thread = lib_create_thread(&asked);
    if (thread < 0 || lib_start_thread(thread, 0) < 0) {
        return 1;
    }
    return 0;
}
