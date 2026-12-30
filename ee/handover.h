// What the kernel is given when it's put in place of another on a console, by TABULA.ELF
// (console/takeover.c, docs/console.md), where the reset gives it nothing: where its files
// are, what to start first in OSDSYS's place, and the numbers the kernel before it kept for
// programs' libraries, which the IOP's side of the link still goes by.

typedef int s32;
typedef unsigned int u32;

enum { HANDOVER = 0x4F484254 }; // "TBHO"

struct Handover {
    u32 magic;
    u32 files, files_size; // The image's files, in the kernel's memory
    u32 entry, gp;         // The first program, already in memory
    u32 numbers[32];
    u32 video_output;      // What GetGsVParam gave: the cable's signal, which a console's start set
    u32 settings;          // The console's settings as its first program gave them to the kernel:
    unsigned char more_settings[4]; // the word, and the four bytes a program's start asks for after it
    char name[64];         // Its one argument
    u32 colours;           // 1: the kernel shows how far it got, as TABULA.ELF does; with 2,
                           // system calls still go the short way, which aren't traced
    u32 status;            // Status as the hand-over found it in kernel mode, for the record
    u32 watch;             // Bits of SMFLG that ask for the first program to be started again
                           // (ee/watch.c); 0 for no watch
    u32 reboot;            // And the bit that asks for a reboot in place of that (ee/reboot.c); 0 for none
    u32 watch_pretend;     // For a test: the kernel acts as if it had seen them, this many
                           // of its looks after the first program starts; 0 for never. With the top bit
                           // set, it's the reboot's bit it acts as if it had seen
};
