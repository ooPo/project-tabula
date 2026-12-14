// VBLANK as a module of its own (docs/iop/pieces.md): the core's own ../vblank.c. Its two
// lines are INTRMAN's and its flag the thread manager's, both asked for through import
// tables.

#define PIECE "VBLANK"
#include "common.c"

s32 lib_register_handler(s32 line, s32 mode, s32 (*function)(void*), void* given); // intrman's 4
s32 lib_enable_line(s32 line);                                                      // intrman's 6
s32 lib_create_flag(const u32* asked);                                              // thevent's 4
s32 lib_system_flag(void);                                                          // thbase's 41
s32 set_flag_from_a_thread(s32 number, u32 bits);                                   // thevent's 6
s32 lib_set_flag(s32 number, u32 bits);                                             // thevent's 7
s32 lib_clear_flag(s32 number, u32 bits);                                           // thevent's 8
s32 lib_wait_flag(s32 number, u32 bits, u32 mode, u32* got);                        // thevent's 10

#include "../vblank.c"

s32 _start(void) {
    if (register_library(exports)) {
        return 1;
    }
    set_vblank();
    // Watched by its absence: with Sony's module away, the system's flag lacked this bit
    // (tests/modules/state over VBLANK). Taken to say the vertical blank's library is up.
    set_flag_from_a_thread(lib_system_flag(), 0x200);
    return 0;
}
