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
//
// The console's settings are four more calls of the S server, as Sony's first program was
// watched to make them when it reads and writes its own (docs/osdsys-screens.md). They're
// kept by the drive in blocks of 15 bytes, each with a 16th that's their sum:
//
// - 0x0E opens them, given three bytes: 0 to read or 1 to write, which of the drive's three
//   areas, and how many blocks. Two words back, 1 and 0.
// - 0x10 reads the blocks opened: 1,032 bytes back, a word that was 2 with two blocks
//   asked, a word of 0, and the blocks' 15 bytes one after another.
// - 0x11 writes them, given 1,024 bytes that start with the blocks' 15 bytes one after
//   another. Two words back, 2 and 0.
// - 0x0F closes them. Two words back, 1 and 0.
//
// To the drive they're its S commands 0x40 to 0x43, a block a command.

#include "core.h"

enum { START_SERVER = 0x80000592, S_SERVER = 0x80000593 };

static u32 start_buffer[16] __attribute__((aligned(16)));
static u32 s_buffer[1024 / 4] __attribute__((aligned(16)));
static u32 answer[1032 / 4] __attribute__((aligned(16)));

enum {
    CALL_READ_CLOCK = 0x01, CALL_WRITE_CLOCK = 0x02, S_READ_CLOCK = 0x08, S_WRITE_CLOCK = 0x09,
    CALL_OPEN_SETTINGS = 0x0E, CALL_CLOSE_SETTINGS = 0x0F, CALL_READ_SETTINGS = 0x10, CALL_WRITE_SETTINGS = 0x11,
    S_OPEN_SETTINGS = 0x40, S_READ_SETTINGS = 0x41, S_WRITE_SETTINGS = 0x42, S_CLOSE_SETTINGS = 0x43,
    BLOCK = 15, MOST_BLOCKS = 32,
};
static u32 blocks_open;

static int settings_call(u32 number, const u8* given) {
    u8 block[16], back[16];
    u8* bytes = (u8*)answer + 8;
    u8* clock = (u8*)answer + 4;
    switch (number) {
    // The clock, as Sony's server was watched to give and take it (tests/boot): a word of 1,
    // then the drive's eight bytes; a set passes the seven after the first on as they come
    case CALL_READ_CLOCK:
        lib_cd_s_command(S_READ_CLOCK, 0, 0, back);
        for (u32 i = 0; i < 8; ++i) {
            clock[i] = back[i];
        }
        answer[0] = 1;
        return 1;
    // A set is refused once the IOP was started with the list for games, as BIOS 2.00's
    // was watched to (1.10's and 1.60's set it): a word of 0, a byte of 0, and the drive
    // isn't asked. So a game can't set the console's clock, and what starts first can.
    case CALL_WRITE_CLOCK:
        if (started_for_a_game) {
            back[0] = 0;
        } else {
            lib_cd_s_command(S_WRITE_CLOCK, given + 1, 7, back);
        }
        clock[0] = back[0];
        for (u32 i = 1; i < 8; ++i) {
            clock[i] = given[i];
        }
        answer[0] = !started_for_a_game;
        return 1;
    case CALL_OPEN_SETTINGS:
        blocks_open = given[2] <= MOST_BLOCKS ? given[2] : MOST_BLOCKS;
        lib_cd_s_command(S_OPEN_SETTINGS, given, 3, back);
        answer[0] = 1;
        return 1;
    case CALL_READ_SETTINGS:
        for (u32 i = 0; i < blocks_open; ++i) {
            lib_cd_s_command(S_READ_SETTINGS, 0, 0, block);
            for (u32 b = 0; b < BLOCK; ++b) {
                bytes[i * BLOCK + b] = block[b];
            }
        }
        answer[0] = blocks_open;
        return 1;
    case CALL_WRITE_SETTINGS:
        for (u32 i = 0; i < blocks_open; ++i) {
            u8 sum = 0;
            for (u32 b = 0; b < BLOCK; ++b) {
                block[b] = given[i * BLOCK + b];
                sum = (u8)(sum + block[b]);
            }
            block[BLOCK] = sum;
            lib_cd_s_command(S_WRITE_SETTINGS, block, sizeof block, back);
        }
        answer[0] = blocks_open;
        return 1;
    case CALL_CLOSE_SETTINGS:
        lib_cd_s_command(S_CLOSE_SETTINGS, 0, 0, back);
        blocks_open = 0;
        answer[0] = 1;
        return 1;
    default:
        return 0;
    }
}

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
    (void)size;
    for (u32 i = 0; i < sizeof answer / 4; ++i) {
        answer[i] = 0;
    }
    if (settings_call(number, buffer)) {
    } else if (number == 3) { // The disc's type, as the drive says it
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
