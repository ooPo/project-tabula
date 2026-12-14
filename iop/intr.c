// Interrupts: which handler each line has, and intrman's calls for a module to give one, let
// its line through and stop it (docs/iop/interrupts.md). The core's own drivers give theirs
// the same way, so a module that takes a driver's place takes its line with it.
//
// A line is a number as PS2SDK's public intrman.h has them: 0 to 31 are the bits of the
// interrupt controller's registers, and 32 up are the DMA controller's channels, which all
// come in on line 3: 32 to 38 the first seven, 39 a bus error, 40 to 45 the other six.
// Sony's was watched to take 0 to 45, and 62 and 63, as lines, and no other number tried.

#ifdef TABULA_PIECE // Built as INTRMAN, a module of its own (modules/intrman.c)
#include "modules/piece.h"
#else
#include "core.h"
#endif

#define DICR REGISTER(0xBF8010F4)
#define DICR2 REGISTER(0xBF801574)

enum {
    NOT_A_LINE = -101, OFF_ALREADY = -102, NOT_LET_THROUGH = -103, HAS_A_HANDLER = -104,
    NO_HANDLER = -105,
    LINES = 64, FIRST_DMA = 32, BUS_ERROR = 39, SECOND_DMA = 40, LAST_DMA = 45,
    DMA_ALL = 1 << 23,
};

static struct {
    s32 (*function)(void*);
    void* given;
} handlers[LINES];

static int is_line(s32 line) {
    return (line >= 0 && line <= LAST_DMA) || line == 62 || line == 63;
}

// Where a DMA channel's line is let through and where it says it has happened: bit 16 and
// bit 24 up, in the register of the controller it's on.
static volatile u32* controller(s32 line, u32* bit) {
    *bit = (u32)(line < BUS_ERROR ? line - FIRST_DMA : line - SECOND_DMA);
    return line < BUS_ERROR ? &DICR : &DICR2;
}

static int is_dma(s32 line) {
    return line >= FIRST_DMA && line <= LAST_DMA && line != BUS_ERROR;
}

static int let_through(s32 line) {
    if (is_dma(line)) {
        u32 bit;
        volatile u32* at = controller(line, &bit);
        return (*at >> (16 + bit)) & 1;
    }
    return line < 32 ? (I_MASK >> line) & 1 : 0;
}

static void stop_line(s32 line) {
    if (is_dma(line)) {
        u32 bit;
        volatile u32* at = controller(line, &bit);
        *at = *at & 0x00FFFFFF & ~(1u << (16 + bit)); // The top byte's bits are put down by writing 1
    } else if (line < 32) {
        I_MASK = I_MASK & ~(1u << line);
    }
}

s32 lib_register_handler(s32 line, s32 mode, s32 (*function)(void*), void* given) {
    (void)mode; // How much of what was running a handler may change: every handler gets all
    if (!is_line(line)) {
        return NOT_A_LINE;
    }
    const u32 status = interrupts_off();
    const int taken = handlers[line].function != 0;
    if (!taken) {
        handlers[line].given = given;
        handlers[line].function = function;
    }
    interrupts_back(status);
    return taken ? HAS_A_HANDLER : 0;
}

s32 lib_release_handler(s32 line) {
    if (!is_line(line)) {
        return NOT_A_LINE;
    }
    const u32 status = interrupts_off();
    const int had = handlers[line].function != 0;
    handlers[line].function = 0;
    interrupts_back(status);
    return had ? 0 : NO_HANDLER;
}

// A line is let through whether it has a handler or not, as Sony's was watched to. Only the
// number's low byte is the line. Sony's own modules pass a DMA channel's with a bit added,
// which was watched to set one more bit for the channel in its controller's word, and
// stopping the line leaves that bit: 0x100 for a channel of the first seven, its bit from
// bit 0 up, and 0x200 for one of the other six, its bit from bit 7 up. That second is how
// the link's way in interrupts when a tag asks. 0x400 changed nothing.
s32 lib_enable_line(s32 line) {
    const s32 added = line & 0x300;
    line &= 0xFF;
    if (!is_line(line)) {
        return NOT_A_LINE;
    }
    const u32 status = interrupts_off();
    if (is_dma(line)) {
        u32 bit;
        volatile u32* at = controller(line, &bit);
        u32 more = 0;
        if (line < BUS_ERROR && added & 0x100) {
            more = 1u << bit;
        } else if (line > BUS_ERROR && added & 0x200) {
            more = 1u << (7 + bit);
        }
        *at = (*at & 0x00FFFFFF) | 1u << (16 + bit) | more;
        DICR = (DICR & 0x00FFFFFF) | DMA_ALL;
        I_MASK = I_MASK | LINE_DMA;
    } else if (line < 32) {
        I_MASK = I_MASK | 1u << line;
    }
    interrupts_back(status);
    return 0;
}

// Stops a line, and says in `was` which line it was: or, of a line that wasn't let through,
// says so there too.
s32 lib_disable_line(s32 line, s32* was) {
    line &= 0xFF;
    if (!is_line(line)) {
        return NOT_A_LINE;
    }
    const u32 status = interrupts_off();
    const int through = let_through(line);
    stop_line(line);
    interrupts_back(status);
    if (was) {
        *was = through ? line : NOT_LET_THROUGH;
    }
    return through ? 0 : NOT_LET_THROUGH;
}

// All interrupts off, and on: by the register that lets them through, which says whether
// they were when it's read and stops them.
s32 lib_interrupts_off(void) {
    return I_CTRL ? 0 : OFF_ALREADY;
}

s32 lib_interrupts_on(void) {
    I_CTRL = 1;
    return 0;
}

enum { KE_CPUDI = -102 };

// The same, saying how they were, and putting that back.
s32 lib_suspend_interrupts(s32* state) {
    const u32 were = I_CTRL;
    if (state) {
        *state = (s32)were;
    }
    return were ? 0 : KE_CPUDI;
}

// Whether an interrupt is being answered.
s32 lib_in_interrupt(void) {
    return in_interrupt;
}

s32 lib_resume_interrupts(s32 state) {
    I_CTRL = (u32)state;
    return 0;
}

// A line's handler is called, and a handler that answers 0 has its line stopped.
static void run(s32 line) {
    if (!handlers[line].function) {
        return;
    }
    const int was = in_interrupt;
    in_interrupt = 1;
    const s32 again = handlers[line].function(handlers[line].given);
    in_interrupt = was;
    if (!again) {
        stop_line(line);
    }
}

// Answers one controller's channels whose flags are up, and says whether any was. A flag
// is answered whether its channel's own bit let it through or a tag's did.
static int run_dma(volatile u32* at, s32 first) {
    const u32 happened = (*at >> 24) & 0x7F;
    for (u32 bit = 0; bit < 7; ++bit) {
        if (happened >> bit & 1) {
            *at = (*at & 0x00FFFFFF) | 1u << (24 + bit); // Put down before it's seen to
            run(first + (s32)bit);
        }
    }
    return happened != 0;
}

// Every line that's raised and let through, the lowest first. A line is put down, by writing
// 0 to it, before what raised it is seen to: seeing to it can raise it again at once.
void run_interrupts(void) {
    const u32 lines = I_STAT & I_MASK;
    for (s32 line = 0; line < 32; ++line) {
        if (!(lines >> line & 1)) {
            continue;
        }
        I_STAT = ~(1u << line);
        if (1u << line == LINE_DMA) {
            // Until no flag is up: the controllers' line is raised once, as their first
            // flag goes up, so a flag that goes up while another is seen to raises nothing,
            // and left up it would keep every later one from raising anything either.
            while (run_dma(&DICR, FIRST_DMA) | run_dma(&DICR2, SECOND_DMA)) {
            }
        } else {
            run(line);
        }
    }
}
