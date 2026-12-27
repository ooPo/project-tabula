# The libraries the core has for a module to call: an export table each, as a module of
# Sony's has, so that a loaded module's imports are joined to these the way they'd be joined
# to Sony's (docs/iop/modules.md). A table is 0x41C00000, a word for the loader, the version,
# the name in eight bytes, and the functions by number, ended by 0. The first four of each
# are the library's own start and end, which nothing calls here. The names, versions and
# numbers are the public ones (PS2SDK's headers); a number that isn't written yet has
# `not_written`.

    .data
    .balign 4

    .globl stdio_exports
stdio_exports:
    .word   0x41C00000, 0, 0x0102
    .ascii  "stdio\0\0\0"
    .word   nothing, nothing, nothing, nothing
    .word   lib_printf                              # 4
    .word   0

    .globl sysclib_exports
sysclib_exports:
    .word   0x41C00000, 0, 0x0101
    .ascii  "sysclib\0"
    .word   nothing, nothing, nothing, nothing
    .word   lib_setjmp, lib_longjmp, not_written    # 4 to 6
    .word   lib_tolower, lib_character_class        # 7, 8
    .word   not_written, not_written                # 9, 10
    .word   lib_memcmp, lib_memcpy                  # 11, 12
    .word   lib_memmove                             # 13
    .word   lib_memset                              # 14
    .word   not_written, not_written, lib_bzero     # 15 to 17
    .word   not_written                             # 18
    .word   lib_sprintf                             # 19
    .word   lib_strcat, not_written, lib_strcmp     # 20 to 22
    .word   lib_strcpy, not_written, not_written    # 23 to 25
    .word   not_written, lib_strlen, not_written    # 26 to 28
    .word   lib_strncmp                             # 29
    .word   lib_strncpy                             # 30
    .word   not_written, lib_strrchr, not_written   # 31 to 33
    .word   not_written, lib_strtok, lib_strtol     # 34 to 36
    .word   not_written, lib_strtoul                # 37, 38
    .word   0

    .globl intrman_exports
intrman_exports:
    .word   0x41C00000, 0, 0x0102
    .ascii  "intrman\0"
    .word   nothing, nothing, nothing, nothing
    .word   lib_register_handler, lib_release_handler   # 4, 5
    .word   lib_enable_line, lib_disable_line       # 6, 7
    .word   lib_interrupts_off, lib_interrupts_on   # 8, 9
    .word   not_written, not_written, not_written   # 10 to 12
    .word   not_written, not_written, not_written   # 13 to 15
    .word   not_written                             # 16
    .word   lib_suspend_interrupts                  # 17
    .word   lib_resume_interrupts                   # 18
    .word   not_written, not_written                # 19, 20
    .word   not_written, not_written                # 21, 22
    .word   lib_in_interrupt                        # 23
    .word   0

    .globl timrman_exports
timrman_exports:
    .word   0x41C00000, 0, 0x0101
    .ascii  "timrman\0"
    .word   nothing, nothing, nothing, nothing
    .word   lib_lend_timer                          # 4
    .word   lib_timer_going, lib_timer_back         # 5, 6
    .word   lib_timer_mode                          # 7
    .word   lib_timer_state, lib_timer_set_count    # 8, 9
    .word   lib_timer_count                         # 10
    .word   lib_timer_set_target, lib_timer_target  # 11, 12
    .word   not_written                             # 13
    .word   not_written, not_written                # 14, 15
    .word   lib_timer_line                          # 16
    .word   0

    .globl sio2man_exports
sio2man_exports:
    .word   0x41C00000, 0, 0x0101
    .ascii  "sio2man\0"
    .word   nothing, nothing, nothing, nothing
    .word   not_written, lib_sio2_control           # 4, 5
    .word   lib_sio2_status_1                       # 6
    .word   not_written, lib_sio2_setting_1         # 7, 8
    .word   not_written, lib_sio2_setting_2         # 9, 10
    .word   lib_sio2_status_2                       # 11
    .word   not_written, lib_sio2_command           # 12, 13
    .word   lib_sio2_status_3                       # 14
    .word   not_written, not_written                # 15, 16
    .word   not_written, not_written                # 17, 18
    .word   not_written, not_written                # 19, 20
    .word   not_written, lib_sio2_interrupt         # 21, 22
    .word   lib_sio2_take                           # 23
    .word   not_written                             # 24
    .word   lib_sio2_transfer                       # 25
    .word   0

    .globl cdvdman_exports
cdvdman_exports:
    .word   0x41C00000, 0, 0x0101
    .ascii  "cdvdman\0"
    .word   nothing, nothing, nothing, nothing
    .word   not_written, lib_cd_standby             # 4, 5
    .word   lib_cd_read, lib_cd_seek                # 6, 7
    .word   lib_cd_error, lib_cd_contents           # 8, 9
    .word   not_written, lib_cd_sync                # 10, 11
    .word   lib_cd_disc_type, lib_cd_disk_ready     # 12, 13
    .word   not_written, lib_cd_stop                # 14, 15
    .word   not_written, not_written, not_written   # 16 to 18
    .word   not_written, not_written, not_written   # 19 to 21
    .word   not_written, not_written, not_written   # 22 to 24
    .word   not_written, not_written, not_written   # 25 to 27
    .word   lib_cd_status                           # 28
    .word   lib_cd_s_command                        # 29
    .word   not_written, not_written                # 30, 31
    .word   not_written, not_written, not_written   # 32 to 34
    .word   not_written, not_written, not_written   # 35 to 37
    .word   lib_cd_pause                            # 38
    .word   0

    .globl thbase_exports
thbase_exports:
    .word   0x41C00000, 0, 0x0101
    .ascii  "thbase\0\0"
    .word   nothing, nothing, nothing, nothing
    .word   lib_create_thread, lib_delete_thread, lib_start_thread    # 4 to 6
    .word   not_written                                               # 7
    .word   lib_exit_thread                                           # 8
    .word   lib_exit_delete_thread, lib_terminate_thread              # 9, 10
    .word   not_written                                               # 11
    .word   not_written, not_written                                  # 12, 13
    .word   lib_change_priority                                       # 14
    .word   lib_change_priority                                       # 15: from a handler
    .word   lib_rotate_ready                                          # 16
    .word   not_written                                               # 17
    .word   lib_release_wait, lib_release_wait                        # 18, 19: and from a handler
    .word   lib_thread_id                                             # 20
    .word   not_written                                               # 21
    .word   lib_thread_status                                         # 22
    .word   lib_thread_status                                         # 23: from a handler
    .word   lib_sleep_thread, lib_wakeup_thread                       # 24, 25
    .word   lib_wakeup_thread                                         # 26: from a handler
    .word   not_written, not_written, not_written                     # 27 to 29
    .word   not_written, not_written, not_written                     # 30 to 32
    .word   lib_delay_thread, lib_system_time                         # 33, 34
    .word   lib_set_alarm, lib_set_alarm                              # 35, 36: and from a handler
    .word   lib_cancel_alarm, lib_cancel_alarm                        # 37, 38
    .word   lib_to_clock                                              # 39
    .word   lib_from_clock                                            # 40
    .word   lib_system_flag                                           # 41
    .word   0

    .globl thmsgbx_exports
thmsgbx_exports:
    .word   0x41C00000, 0, 0x0101
    .ascii  "thmsgbx\0"
    .word   nothing, nothing, nothing, nothing
    .word   lib_create_box, lib_delete_box          # 4, 5
    .word   lib_send_box, lib_send_box              # 6, 7: and from a handler
    .word   lib_receive_box, lib_poll_box           # 8, 9
    .word   not_written                             # 10
    .word   not_written, not_written                # 11, 12
    .word   0

    .globl sifcmd_exports
sifcmd_exports:
    .word   0x41C00000, 0, 0x0101
    .ascii  "sifcmd\0\0"
    .word   nothing, nothing, nothing, nothing
    .word   not_written, not_written                                  # 4, 5
    .word   lib_get_number, lib_set_number                            # 6, 7
    .word   lib_set_handlers                                          # 8
    .word   not_written                                               # 9
    .word   lib_add_handler, lib_remove_handler                       # 10, 11
    .word   lib_send_command, lib_send_command                        # 12, 13
    .word   nothing                                                   # 14: the link is up already
    .word   lib_bind_server, lib_call_server                          # 15, 16
    .word   lib_register_server                                       # 17
    .word   not_written                                               # 18
    .word   lib_set_queue                                             # 19
    .word   lib_next_request, lib_make_request                        # 20, 21
    .word   lib_serve_queue                                           # 22
    .word   lib_fetch                                                 # 23
    .word   lib_remove_server, lib_remove_queue                       # 24, 25
    .word   0

    .globl ioman_exports
ioman_exports:
    .word   0x41C00000, 0, 0x0101
    .ascii  "ioman\0\0\0"
    .word   nothing, nothing, nothing, nothing
    .word   core_open, core_close, core_read, core_write, core_lseek   # 4 to 8
    .word   not_written, not_written, not_written   # 9 to 11
    .word   not_written, not_written, not_written   # 12 to 14
    .word   not_written, not_written, not_written   # 15 to 17
    .word   not_written, not_written                # 18, 19
    .word   lib_add_device, lib_delete_device       # 20, 21
    .word   0

    .globl sysmem_exports
sysmem_exports:
    .word   0x41C00000, 0, 0x0101
    .ascii  "sysmem\0\0"
    .word   nothing, nothing, nothing, nothing
    .word   lib_allocate, take_back                 # 4, 5
    .word   lib_memory_size                         # 6
    .word   lib_memory_largest                      # 7
    .word   lib_memory_free                         # 8
    .word   lib_block_start, lib_block_size         # 9, 10
    .word   not_written, not_written, not_written   # 11 to 13
    .word   nothing, nothing                        # 14, 15: the kernel's printing and its
                                                    # setting, which print nothing and answer 0
    .word   0

    .globl heaplib_exports
heaplib_exports:
#include "tables/heaplib.inc"

    .globl loadcore_exports
loadcore_exports:
    .word   0x41C00000, 0, 0x0101
    .ascii  "loadcore"
    .word   nothing, nothing, nothing, lib_loadcore_data
    .word   nothing, nothing                        # 4, 5: the caches' flushes, which the core has none of yet
    .word   lib_register_library                    # 6
    .word   lib_release_library                     # 7
    .word   not_written, not_written                # 8, 9
    .word   not_written                             # 10
    .word   lib_query_library                       # 11
    .word   lib_boot_mode                           # 12
    .word   0

    .globl thevent_exports
thevent_exports:
    .word   0x41C00000, 0, 0x0101
    .ascii  "thevent\0"
    .word   nothing, nothing, nothing, nothing
    .word   lib_create_flag, lib_delete_flag        # 4, 5
    .word   lib_set_flag, lib_set_flag              # 6, 7: and from a handler
    .word   lib_clear_flag, lib_clear_flag          # 8, 9
    .word   lib_wait_flag, lib_poll_flag            # 10, 11
    .word   0

    .globl sifman_exports
sifman_exports:
    .word   0x41C00000, 0, 0x0101
    .ascii  "sifman\0\0"
    .word   nothing, nothing, nothing, nothing
    .word   not_written                             # 4
    .word   nothing                                 # 5: the link is up already
    .word   lib_sif_let_in                          # 6
    .word   lib_sif_send, lib_sif_sent              # 7, 8
    .word   not_written, not_written, not_written   # 9 to 11
    .word   not_written, not_written, not_written   # 12 to 14
    .word   not_written, not_written, not_written   # 15 to 17
    .word   not_written, not_written, not_written   # 18 to 20
    .word   lib_sif_ee_flags, lib_sif_put_down_ee_flags   # 21, 22
    .word   lib_sif_flags, lib_sif_set_flags        # 23, 24
    .word   lib_sif_ee_buffer                       # 25
    .word   lib_sif_buffer, lib_sif_set_buffer      # 26, 27
    .word   not_written                             # 28
    .word   lib_sif_is_up                           # 29
    .word   0

    .globl thsemap_exports
thsemap_exports:
    .word   0x41C00000, 0, 0x0102
    .ascii  "thsemap\0"
    .word   nothing, nothing, nothing, nothing
    .word   lib_create_semaphore, lib_delete_semaphore    # 4, 5
    .word   lib_signal_semaphore, lib_signal_semaphore    # 6, 7: and from a handler
    .word   lib_wait_semaphore, lib_poll_semaphore        # 8, 9
    .word   0

    .globl dmacman_exports
dmacman_exports:
#include "tables/dmacman.inc"

    .globl modload_exports
modload_exports:
    .word   0x41C00000, 0, 0x0101
    .ascii  "modload\0"
    .word   nothing, nothing, nothing, nothing
    .word   lib_reboot_start                        # 4
    .word   not_written, not_written                # 5, 6
    .word   lib_load_start_module                   # 7
    .word   not_written, not_written                # 8, 9
    .word   not_written, not_written, not_written   # 10 to 12
    .word   nothing                                 # 13: a function for checking signed files, which the core loads none of
    .word   0

    .globl vblank_exports
vblank_exports:
#include "tables/vblank.inc"

# Libraries that are there by name, as a module finds when it asks, with no function written
# yet: each comes with the piece of the boot list that Sony's comes with (boot.c).
    .macro  library_to_come label, name
    .globl  \label
\label:
    .word   0x41C00000, 0, 0x0101
1:  .ascii  "\name"
    .fill   8 - (. - 1b), 1, 0
    .word   nothing, nothing, nothing, nothing
    .word   0
    .endm

    .globl excepman_exports
excepman_exports:
    .word   0x41C00000, 0, 0x0102
    .ascii  "excepman"
    .word   nothing, nothing, nothing, not_written
    .word   lib_exception_handler, lib_exception_handler_at           # 4, 5
    .word   lib_exception_handler_for_any                             # 6
    .word   lib_release_exception_handler                             # 7
    .word   lib_release_exception_handler_for_any                     # 8
    .word   0

    library_to_come ssbusc_exports, ssbusc
    library_to_come thfpool_exports, thfpool
    library_to_come thvpool_exports, thvpool

# Enters a module: s32 enter_module(u32 entry, u32 gp, s32 argc, char** argv). The module
# gets its own `gp`, and the core's comes back after. The return address is loaded an
# instruction before the jump that uses it and not right before: on this processor what a
# load brings isn't there for the very next instruction.
    .text
    .set    noreorder
    .globl  enter_module
enter_module:
    addiu   $sp, $sp, -32
    sw      $31, 28($sp)
    sw      $28, 24($sp)
    move    $8, $4
    move    $28, $5
    move    $4, $6
    move    $5, $7
    jalr    $8
    nop
    lw      $31, 28($sp)
    lw      $28, 24($sp)
    jr      $31
    addiu   $sp, $sp, 32

# setjmp and longjmp: the registers a function has to keep, the stack and where to go back
# to, in the twelve words a module's buffer has. What longjmp is given is what setjmp
# returns the second time, 0 as well: Sony's was watched to return it as it is.
    .globl  lib_setjmp
lib_setjmp:
    sw      $31, 0($4)
    sw      $29, 4($4)
    sw      $30, 8($4)
    sw      $16, 12($4)
    sw      $17, 16($4)
    sw      $18, 20($4)
    sw      $19, 24($4)
    sw      $20, 28($4)
    sw      $21, 32($4)
    sw      $22, 36($4)
    sw      $23, 40($4)
    sw      $28, 44($4)
    jr      $31
    move    $2, $0

    .globl  lib_longjmp
lib_longjmp:
    lw      $31, 0($4)
    lw      $29, 4($4)
    lw      $30, 8($4)
    lw      $16, 12($4)
    lw      $17, 16($4)
    lw      $18, 20($4)
    lw      $19, 24($4)
    lw      $20, 28($4)
    lw      $21, 32($4)
    lw      $22, 36($4)
    lw      $23, 40($4)
    lw      $28, 44($4)
    jr      $31
    move    $2, $5
