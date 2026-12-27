// What the IOP's core's files share. The core is Tabula's own program for the IOP: C and a
// little assembly for an R3000, with nothing of PS2SDK's and nothing of Sony's. What it
// answers is what a program's library asks of Sony's modules (docs/history/sif-and-iop.md).

#pragma once

typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef int s32;

#define REGISTER(address) (*(volatile u32*)(address))

// --- start.S
u32 interrupts_off(void);         // Returns Status as it was
void interrupts_back(u32 status); // Puts back what interrupts_off returned
void interrupts_on(void);

// --- main.c
void say(const char* text);
void say_byte(char byte);
void say_hex(u32 value);
void stop(const char* why) __attribute__((noreturn));
void copy(void* to, const void* from, u32 bytes);
int same_text(const char* a, const char* b);
u32* interrupt(u32 cause, u32* frame); // Answers the frame to come back by

// --- cdvd.c: the drive, and disc.c: its disc's files
struct ReadMode {
    u8 tries, speed, pattern, pad;
};
s32 lib_cd_read(u32 sector, u32 count, void* to, const struct ReadMode* mode);
s32 lib_cd_sync(s32 at_once);
s32 lib_cd_disk_ready(s32 at_once);
s32 lib_cd_error(void);
s32 lib_cd_disc_type(void);
s32 lib_cd_s_command(u32 command, const u8* given, u32 size, u8* answer);
int disc_file(const char* path, u32* first, u32* size);
int disc_read(u32 first, u32 at, void* to, u32 size);

// --- boot.c: the pieces, the libraries there are, and the restart
void boot_first(void);
void boot_rest(void);
void add_library(const u32* table);
void library_called_by(const u32* library, u32* calls);
void forget_callers(const u8* from, const u8* to);
const u32* library_named(const u32* name);
void restart_with(const char* text) __attribute__((noreturn));
extern int hold_threads; // thread.c: no other thread is given its turn
extern int started_for_a_game; // boot.c: this start was asked for with the ROM's list for games

// --- heap.c: the memory the core lends
void set_heap(u32 end);
void heap_grows_to(u32 end);
u32 heap_free(void);
void* lend(u32 bytes); // 0 when there isn't that much
int take_back(void* memory);
void* lib_allocate(s32 way, u32 bytes, void* at); // sysmem's own call: 0 from the bottom

// --- sif.c: the link to the EE
enum { PACKET_WORDS = 28 }; // A command is at most 112 bytes

// A server of remote calls and the queue it's on, in PS2SDK's public layouts
// (sifrpc-common.h): the memory is whose server it is, and SIFCMD's to keep its place in.
struct Queue;
struct Served {
    u32 id;
    void* (*function)(s32 number, void* buffer, s32 size);
    void* buffer;
    s32 size;
    void* end_function;
    void* end_buffer;
    s32 end_size;
    u32 client, packet;
    s32 number;
    u32 answer_to;
    s32 answer_size, mode, answer_id;
    struct Served* link; // The next server on its queue
    struct Served* next; // The next with a call waiting
    struct Queue* queue;
};
struct Queue {
    s32 thread, active;
    struct Served* servers;
    struct Served* first; // Of the calls waiting
    struct Served* last;
    struct Queue* next;
};

// One of the core's own servers: `function` gets the call's number and what was sent, in
// `buffer`, and returns where its answer is.
struct Server {
    u32 id;
    void* (*function)(u32 number, void* buffer, u32 size);
    void* buffer;
    struct Served served;
};

void restart(void) __attribute__((noreturn)); // main.c: the core goes back to the reset
void set_sif(void);
void set_exceptions(void); // excepman.c: before the first interrupt or system call
const u8* carried_file(const char* name, u32* size); // files.c: 0 unless handed an IOP
void lib_sif_set_flags(u32 bits);
void give_back(void); // main.c: the next restart goes to the reset's address, handed or not
void set_commands(void);
void system_flag(u32 set, u32 clear); // thread.c: the kernel's own event flag
void set_heap_service(void);
void set_vblank(void); // vblank.c
// thread.c: event flags, as thevent's calls
s32 lib_create_flag(const u32* asked);
s32 lib_set_flag(s32 number, u32 bits);
s32 lib_clear_flag(s32 number, u32 bits);
s32 lib_wait_flag(s32 number, u32 bits, u32 mode, u32* got);
void set_secrman(void); // secrman.c: the emulator's only
void sif_started(void); // Tells the EE the IOP is up
void send_to_ee(const void* from, u32 to, u32 bytes);  // Memory to the EE's memory
// --- servers.c: the core's servers, on whichever SIFCMD there is
void start_servers(void);
void add_server(struct Server* server);
void fetch_from_ee(u32 from, void* to, u32 bytes);     // Memory from the EE's: asks, and waits

// --- files.c: the file service and the heap's
void set_files(void);
s32 core_open(const char* name, s32 flags);
s32 core_read(s32 number, void* to, s32 size);
s32 core_lseek(s32 number, s32 offset, s32 whence);

// --- thread.c: the core's threads
void set_threads(void);
u32* scheduled(u32* frame); // Whose frame to come back by, at an exception's end
void threads_idle(void);    // Lets what's ready run
struct Asked { // What a thread is made by, as CreateThread is given it
    u32 attribute, option, function, stack_size, priority;
};
s32 make_thread(const struct Asked* asked, u32 gp);
s32 lib_start_thread(s32 number, u32 argument);
s32 lib_sleep_thread(void);
s32 lib_thread_id(void);
s32 lib_wakeup_thread(s32 number);
void core_wait(void);        // A wait that isn't sleep, for the core's drivers
void core_wake(s32 number);
void start_sio2(void);

// A transfer through SIO2, in the layout of PS2SDK's public sio2_transfer_data_t.
struct Transfer {
    u32 status_1;
    u32 setting_1[4], setting_2[4];
    u32 status_2;
    u32 commands[16];
    u32 status_3;
    u32 out_size, in_size; // Out to the device, and in from it
    const u8* out;
    u8* in;
    u32 out_block[3], in_block[3]; // For the DMA's channels: not used yet
};
void lib_sio2_take(void);
s32 lib_sio2_transfer(struct Transfer* transfer);
void sio2_interrupt(void);
#define I_STAT REGISTER(0xBF801070)
#define I_MASK REGISTER(0xBF801074)
#define I_CTRL REGISTER(0xBF801078)
enum { LINE_CDVD = 1 << 2, LINE_DMA = 1 << 3, LINE_SIO2 = 1 << 17 };
// --- intr.c: the lines' handlers
void run_interrupts(void);
s32 lib_register_handler(s32 line, s32 mode, s32 (*function)(void*), void* given);
s32 lib_enable_line(s32 line);
void set_cdvd(void);
void set_cdvdfsv(void);
void cdvd_interrupt(void);
extern int in_interrupt; // An interrupt is being answered: nothing gives way until its end
s32 lib_delete_thread(s32 number);
int thread_is_dormant(s32 number);
void thread_tells_at_end(s32 number, s32 whom); // Wakes `whom` when the thread ends

// --- module.c: loading a module, and the service that asks for it
void set_modules(void);
s32 load_module(const char* name, const char* arguments, u32 size, s32* result);
// A module whose file is in memory already: with no name it's given no arguments at all
s32 start_module(const u8* file, const char* name, const char* arguments, u32 size, s32* result);
s32 lib_exit_thread(void);
