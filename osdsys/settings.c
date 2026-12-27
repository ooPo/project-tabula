// The console's settings, which the drive keeps (docs/osdsys.md): read as Tabula's first
// program starts, and handed to the kernel as the word a game asks it for. Included by
// osdsys.c, after link.h.
//
// They're asked of the drive's server as Sony's first program was watched to ask
// (docs/osdsys-screens.md): opened, read or written, and closed, two blocks of 15 bytes of
// the drive's second area. What's known of them is the second block's first four bytes,
// from watching Sony's change each of its settings and what a game was handed after:
//
//   byte 0   bit 0     Digital Out (Optical): 0 on, 1 off
//            bits 1-2  Screen Size: 0 is 4:3, 1 Full, 2 16:9
//            bit 3     Component Video Out: 0 RGB, 1 Y Cb/Pb Cr/Pr
//            bit 4     was 1, and came to a game as it was; bit 5 was 1 and didn't
//   byte 1   bits 0-4  Language: 1 English, 2 French, 3 Spanish, 4 German, 5 Italian,
//                      6 Dutch, 7 Portuguese
//   byte 2   bits 0-2  with byte 3, the time zone: minutes ahead of Greenwich, in eleven
//                      bits with a sign. They came to a game as its word's top eleven
//            bit 3     Daylight Savings Time: 1 shows the clock an hour on
//            bit 4     Time Format: 0 the 24 hour clock, 1 the 12 hour
//            bits 5-6  Date Format: 0 YYYY/MM/DD, 1 MM/DD/YYYY, 2 DD/MM/YYYY
//            bit 7     was 1
//
// Everything else of the two blocks is written back as it was read.

enum {
    SETTINGS_SERVICE = 0x80000593,
    SETTINGS_OPEN = 0x0E, SETTINGS_CLOSE = 0x0F, SETTINGS_READ = 0x10, SETTINGS_WRITE = 0x11,
    FOR_SETTINGS_READ = 0, FOR_SETTINGS_WRITE = 1, SETTINGS_AREA = 1, SETTINGS_BLOCKS = 2, SETTINGS_BLOCK = 15,
    K_SetOsdConfigParam = 0x4A, K_SetOsdConfigParam2 = 0x6E,
    ENGLISH = 1,
};

static u8 settings[SETTINGS_BLOCKS * SETTINGS_BLOCK];
static u8 settings_sent[64] __attribute__((aligned(64)));
static u32 settings_word __attribute__((aligned(16)));
static u8 settings_more[16] __attribute__((aligned(16)));
static u32 settings_server, settings_buffer;
#define OWN_SETTINGS (settings + SETTINGS_BLOCK) // The second block, where what's known is

static void settings_open(u32 mode) {
    u8* sent = AROUND_THE_CACHE(settings_sent);
    sent[0] = (u8)mode, sent[1] = SETTINGS_AREA, sent[2] = SETTINGS_BLOCKS, sent[3] = 0;
    call(settings_server, settings_buffer, SETTINGS_OPEN, settings_sent, 16, 8);
}

// The word a game is handed when it asks for the settings, as Sony's makes it of them: a
// fit to what a disc's program was handed under Sony's with each setting changed
// (tests/boot). Bits 13 to 15 were 2 every time under BIOS 2.00, and 1 under 1.60: they're
// taken to say which form the settings have.
static void hand_settings_to_kernel(void) {
    const u8* own = OWN_SETTINGS;
    settings_word = (own[0] & 0x1Fu) | 2u << 13 | (own[1] & 0x1Fu) << 16 | ((own[2] & 7u) << 8 | own[3]) << 21;
    sys(K_SetOsdConfigParam, (u32)&settings_word, 0, 0, 0);
    // And by the kernel's second call, three of the clock's options: the top four bits of
    // its second byte were daylight saving, the 12 hour clock and the date's format, as
    // they are in the drive's byte, in what a disc's program was handed under Sony's
    // The first, third and fourth bytes were 2, 2 and 1 under BIOS 2.00 whatever the
    // options, and 0 under 1.60: what they say isn't known
    settings_more[0] = 2, settings_more[2] = 2, settings_more[3] = 1;
    settings_more[1] = (u8)((own[2] >> 3 & 0xF) << 4);
    sys(K_SetOsdConfigParam2, (u32)settings_more, sizeof settings_more, 0, 0);
}

// Read from the drive. A console whose settings were never made has a language of 0 there,
// which would be Japanese: Tabula takes it as English until one is chosen.
static void read_console_settings(void) {
    settings_server = bind(SETTINGS_SERVICE, &settings_buffer);
    if (!settings_server) {
        return;
    }
    settings_open(FOR_SETTINGS_READ);
    const u8* back = (const u8*)call(settings_server, settings_buffer, SETTINGS_READ, settings_sent, 0, 8 + sizeof settings);
    for (u32 i = 0; i < sizeof settings; ++i) {
        settings[i] = back[8 + i];
    }
    call(settings_server, settings_buffer, SETTINGS_CLOSE, settings_sent, 0, 8);
    if (!(OWN_SETTINGS[1] & 0x1F)) {
        OWN_SETTINGS[1] |= ENGLISH;
    }
    hand_settings_to_kernel();
}

// Written back to the drive, at once when one is changed, as Sony's does. Only the screens
// change one, and an image without them has no use for this.
#ifdef STANDS_ALONE
static void write_console_settings(void) {
    u8* sent = AROUND_THE_CACHE(settings_sent);
    if (!settings_server) {
        return;
    }
    settings_open(FOR_SETTINGS_WRITE);
    for (u32 i = 0; i < sizeof settings_sent; ++i) {
        sent[i] = i < sizeof settings ? settings[i] : 0;
    }
    call(settings_server, settings_buffer, SETTINGS_WRITE, settings_sent, 32, 8);
    call(settings_server, settings_buffer, SETTINGS_CLOSE, settings_sent, 0, 8);
    hand_settings_to_kernel();
}
#endif
