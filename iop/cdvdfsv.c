// The drive's servers, under the numbers of Sony's CDVDFSV: what a program's library asks of
// the drive over the link. A game asks little here before it restarts the IOP with its own
// (docs/iop/restart.md): the census's first game makes two calls, and what Sony's answered
// them was watched on the link in Project Emotion's emulator, under BIOS 1.60. Those two are
// written, and any other call says it isn't and answers nothing.
//
// - Server 0x80000592, call 0, the start, given a word that was 0: 16 bytes, the first word 1.
// - Server 0x80000593, the drive's S commands by their numbers, call 0x22, given a word that
//   was 1: a word of 0. Nothing is sent to the drive for it here.
// - Server 0x80000596 wasn't there: the game asked for it eighteen times and went on.

#include "core.h"

enum { START_SERVER = 0x80000592, S_SERVER = 0x80000593 };

static u32 start_buffer[16] __attribute__((aligned(16)));
static u32 s_buffer[16] __attribute__((aligned(16)));
static u32 answer[4] __attribute__((aligned(16)));

static void* start_service_call(u32 number, void* buffer, u32 size) {
    (void)buffer, (void)size;
    answer[0] = answer[1] = answer[2] = answer[3] = 0;
    if (number == 0) {
        answer[0] = 1;
    } else {
        say("tabula: the drive's start server was asked for a call not written, ");
        say_hex(number);
        say("\n");
    }
    return answer;
}

static void* s_service_call(u32 number, void* buffer, u32 size) {
    (void)buffer, (void)size;
    answer[0] = answer[1] = answer[2] = answer[3] = 0;
    if (number == 3) { // The disc's type, as the drive says it
        answer[0] = (u32)lib_cd_disc_type();
    } else if (number != 0x22) {
        say("tabula: the drive's S server was asked for a call not written, ");
        say_hex(number);
        say("\n");
    }
    return answer;
}

static struct Server start_server = {START_SERVER, start_service_call, start_buffer, {0}};
static struct Server s_server = {S_SERVER, s_service_call, s_buffer, {0}};

void set_cdvdfsv(void) {
    add_server(&start_server);
    add_server(&s_server);
}
