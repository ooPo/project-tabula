# Builds build/tabula.bin, the ROM image. The compiler and the linker run in the ps2dev
# container (scripts/ps2dev); the image is packed here (tools/mkrom).
#
#   make          the image
#   make check    boots it in Project Emotion's emulator and looks for the kernel's first line
#   make test     asks Tabula's kernel what the probes asked a console's
#   make whole    asks the kernel and the IOP's core together, by the probes as a console's
#   make clean

EMOTION ?= ../project-emotion
EMULATOR ?= $(EMOTION)/build/release/src/ps2emu

CC := mips64r5900el-ps2-elf-gcc
OBJCOPY := mips64r5900el-ps2-elf-objcopy
# Freestanding: nothing of PS2SDK's, and no call the compiler makes up for a loop.
CFLAGS := -O2 -G0 -Wall -Wextra -Werror -ffreestanding -fno-builtin -nostdlib \
          -fno-tree-loop-distribute-patterns -fno-pic -mno-abicalls
LDFLAGS := -nostdlib -Wl,--build-id=none -Wl,-zmax-page-size=128

all: build/tabula.bin

build/reset.bin: rom/reset.S rom/reset.c rom/reset.ld
	@mkdir -p build
	scripts/ps2dev sh -c "$(CC) $(CFLAGS) $(LDFLAGS) -T rom/reset.ld rom/reset.S rom/reset.c \
	    -o build/reset.elf && $(OBJCOPY) -O binary build/reset.elf $@"

KERNEL := ee/start.S ee/exception.S ee/shortest.S ee/cache.S $(wildcard ee/*.c)
build/kernel.bin: $(KERNEL) ee/kernel.h ee/handover.h ee/kernel.ld iop/linkcalls.h
	@mkdir -p build
	scripts/ps2dev sh -c "$(CC) $(CFLAGS) $(LDFLAGS) -T ee/kernel.ld $(KERNEL) \
	    -o build/kernel.elf && $(OBJCOPY) -O binary build/kernel.elf $@"

# The same kernel with the shortest way's routines left out of the table (ee/shortest.S), so
# that each of their calls reaches its function in C: the probes are run on both, and the
# function is the rule a routine is held to (docs/ee-kernel/way-in.md).
build/functions/kernel.bin: $(KERNEL) ee/kernel.h ee/handover.h ee/kernel.ld iop/linkcalls.h
	@mkdir -p build/functions
	scripts/ps2dev sh -c "$(CC) $(CFLAGS) $(LDFLAGS) -DNO_ROUTINES -T ee/kernel.ld $(KERNEL) \
	    -o build/functions/kernel.elf && $(OBJCOPY) -O binary build/functions/kernel.elf $@"

# The IOP's core, for an R3000, by the IOP's own compiler.
IOP_CC := mipsel-none-elf-gcc
IOP_CFLAGS := -O2 -G0 -Wall -Wextra -Werror -mips1 -msoft-float -ffreestanding -fno-builtin \
    -nostdlib -fno-pic -mno-abicalls -fno-tree-loop-distribute-patterns -Wl,--build-id=none
# NO_SECRMAN=1 leaves the library under SECRMAN's name out of the core as well as out of
# the ROM's files (docs/iop/secrman.md). build/flags remembers which way the last build
# went, and for which region (docs/romver.md), so that changing either builds the core and
# the image again.
ifdef NO_SECRMAN
IOP_CFLAGS += -DNO_SECRMAN
endif
REGION ?= A
FLAGS := $(if $(NO_SECRMAN),no-secrman,secrman) region-$(REGION)
build/flags: FORCE
	@mkdir -p build; [ "$$(cat $@ 2>/dev/null)" = "$(FLAGS)" ] || echo "$(FLAGS)" > $@
FORCE:

IOPCORE := iop/start.S iop/imports.S iop/exports.S iop/blob.S $(wildcard iop/*.c)

# What starts a game's own SYSMEM and LOADCORE (iop/starter/starter.c): the core has it to
# copy to its place.
build/starter.bin: iop/starter/start.S iop/starter/starter.c iop/starter/starter.ld iop/irx.h iop/registers.h
	@mkdir -p build
	scripts/ps2dev sh -c "$(IOP_CC) $(IOP_CFLAGS) -T iop/starter/starter.ld iop/starter/start.S \
	    iop/starter/starter.c -lgcc -o build/starter.elf && \
	    mipsel-none-elf-objcopy -O binary build/starter.elf $@"

# The pieces of the core that are modules of their own, for a game's LOADCORE to load
# (docs/history/milestone-4.md). The toolchain's link file and iopfixup make the module's file.
# SYSMEM's table is the first thing in its code, where LOADCORE's place is told to find it
FIXUP_sysmem := --allow-zero-text
PIECE_CFLAGS := -O2 -G0 -Wall -Wextra -Werror -mips1 -msoft-float -ffreestanding -fno-builtin \
    -mno-explicit-relocs -fno-toplevel-reorder -DTABULA_PIECE -Iiop
build/modules/%.irx: iop/modules/%.c iop/modules/%.S iop/modules/piece.h iop/modules/piece.inc \
    iop/modules/common.c iop/modules/cardcalls.h iop/registers.h iop/linkcalls.h $(wildcard iop/*.c iop/tables/*.inc)
	@mkdir -p build/modules
	scripts/ps2dev sh -c "$(IOP_CC) $(PIECE_CFLAGS) -c iop/modules/$*.S -o build/modules/$*-s.o && \
	    $(IOP_CC) $(PIECE_CFLAGS) -c iop/modules/$*.c -o build/modules/$*-c.o && \
	    $(IOP_CC) -T\$$PS2SDK/iop/startup/linkfile -o build/modules/$*.elf build/modules/$*-s.o \
	    build/modules/$*-c.o -nostdlib -dc -r && \
	    mipsel-none-elf-strip --strip-unneeded --remove-section=.pdr --remove-section=.comment \
	    -o build/modules/$*.stripped.elf build/modules/$*.elf && \
	    iopfixup $(FIXUP_$*) -o $@ build/modules/$*.stripped.elf"

build/iopcore.bin: $(IOPCORE) iop/core.h iop/irx.h iop/again.h iop/handed.h iop/notes.h iop/registers.h iop/linkcalls.h iop/core.ld build/starter.bin build/flags
	@mkdir -p build
	scripts/ps2dev sh -c "$(IOP_CC) $(IOP_CFLAGS) -T iop/core.ld $(IOPCORE) -lgcc \
	    -o build/iopcore.elf && mipsel-none-elf-objcopy -O binary build/iopcore.elf $@"

# The program the kernel starts, which starts a disc's program (docs/osdsys.md).
# In an image with the cards' module it keeps the play history on the card too
# (osdsys/history.c). build/osdsys-plain.elf never does: it's the one a hand-over carries,
# over an IOP that isn't Tabula's.
OSDSYS_SOURCES := osdsys/start.S osdsys/osdsys.c osdsys/settings.c osdsys/history.c osdsys/screens.c osdsys/font.h \
    osdsys/osdsys.ld eeload/link.h iop/modules/cardcalls.h iop/linkcalls.h
build/osdsys.elf: $(OSDSYS_SOURCES) build/flags
	@mkdir -p build
	scripts/ps2dev sh -c "$(CC) $(CFLAGS) $(if $(NO_SECRMAN),,-DSTANDS_ALONE -DREGION=\'$(REGION)\') $(LDFLAGS) -T osdsys/osdsys.ld osdsys/start.S osdsys/osdsys.c -o $@"
build/osdsys-plain.elf: $(OSDSYS_SOURCES)
	@mkdir -p build
	scripts/ps2dev sh -c "$(CC) $(CFLAGS) $(LDFLAGS) -T osdsys/osdsys.ld osdsys/start.S osdsys/osdsys.c -o $@"

# EELOAD, which the kernel runs to start a program from a file (docs/ee-kernel/loadexec.md).
build/eeload.elf: eeload/start.S eeload/eeload.c eeload/eeload.ld eeload/link.h iop/linkcalls.h
	@mkdir -p build
	scripts/ps2dev sh -c "$(CC) $(CFLAGS) $(LDFLAGS) -T eeload/eeload.ld eeload/start.S eeload/eeload.c -o $@"

# ROMVER, which programs read to know the BIOS's version and the console's region: 16 bytes,
# a version, a region's letter, a kind's letter, a date and a new line (docs/romver.md). The
# version is the Sony BIOS whose behaviour Tabula gives, the region is REGION (A for the
# Americas, E for Europe, J for Japan), and the date is the last commit's, so that the same
# source builds the same image. A copy of the source that isn't git's gets a date kept here.
ROMVER_DATE := $(shell git log -1 --format=%cd --date=format:%Y%m%d 2>/dev/null || echo 20261212)
build/romver: Makefile build/flags $(wildcard .git/HEAD .git/refs/heads/*)
	@mkdir -p build
	printf '0200%sC%s\n\0' "$(REGION)" "$(ROMVER_DATE)" > $@

# The pieces' files, each under the name the boot list has for it (docs/iop/pieces.md): what
# a game's own LOADCORE loads for the names its image leaves out. SECRMAN's is for the
# emulator only: an image for a console is made with NO_SECRMAN=1, and has no such file.
ROM_PIECES := SYSMEM=sysmem EXCEPMAN=excepman INTRMANP=intrman INTRMANI=intrman SSBUSC=ssbusc DMACMAN=dmacman \
    TIMEMANP=leaves HEAPLIB=heaplib EECONF=leaves VBLANK=vblank IGREETING=leaves REBOOT=reboot
# An image that stands alone has three more. The cards' module is the ROM's MCMAN; it's
# written for an emulator's card (docs/iop/card.md), so an image for a console is made
# without it. OSDPAD is the controllers' module of the first program's screens
# (docs/osdsys.md), which need the cards' module too.
ifndef NO_SECRMAN
ROM_PIECES += SECRMAN=secrman MCMAN=mcman OSDPAD=pad
endif
PIECE_FILES := $(sort $(foreach piece,$(ROM_PIECES),build/modules/$(lastword $(subst =, ,$(piece))).irx))

build/tabula.bin: build/reset.bin build/kernel.bin build/iopcore.bin build/eeload.elf build/osdsys.elf build/romver tools/mkrom $(PIECE_FILES) build/flags
	tools/mkrom -o $@ RESET=build/reset.bin ROMVER=build/romver KERNEL=build/kernel.bin \
	    IOPCORE=build/iopcore.bin EELOAD=build/eeload.elf OSDSYS=build/osdsys.elf \
	    $(foreach piece,$(ROM_PIECES),$(firstword $(subst =, ,$(piece)))=build/modules/$(lastword $(subst =, ,$(piece))).irx)

# The IOP's line comes after a little over a tenth of a second of the EE's time, 30 million
# cycles, which this stopped at until the core had grown past it: twice that now.
check: build/tabula.bin
	@$(EMULATOR) --bios build/tabula.bin --software-gs --iop-console-port 60000000 2>&1 \
	    | grep -a "tabula:" | tee build/check.log
	@grep -q "the EE's kernel is up" build/check.log \
	    && grep -q "the IOP's core is up" build/check.log \
	    || { echo "check: a processor's line didn't come"; exit 1; }
	@scripts/doc-check && echo "check: passed"

# Every check that needs a BIOS of Sony's, with its date and result kept (scripts/sony-check).
sony: build/tabula.bin
	@scripts/sony-check

# Asks Tabula's kernel what each probe asked a console's (tests/results).
TESTS := sema thread thread2 thread3 setsyscall start intc dmac exec tlb alarm vsync display vparam modes sif sysregs deci2 handlergp sbus execkeep alarmsign iforms promise calls thread4 small timer counts config misc reset ownalarm intrregs alarmlong
test: build/tabula.bin
	@for probe in $(TESTS); do scripts/probe $$probe --tabula || exit 1; done; \
	    for probe in $(TESTS); do said=$$(scripts/probe $$probe --tabula --functions 2>&1) \
	        || { echo "$$said"; exit 1; }; done; \
	    echo "test: passed, by the routines and by their functions"

# The same asked of the kernel and the IOP's core together: each probe as built for a console,
# which starts and prints through the IOP, and the one that sends to it.
whole: build/tabula.bin
	@for probe in $(TESTS) sifdma file tty; do scripts/probe $$probe --tabula --whole || exit 1; done; \
	    for test in $(sort $(notdir $(patsubst %/,%,$(wildcard tests/modules/*/)))); do \
	        scripts/module-test $$test || exit 1; done; \
	    scripts/whole-check || exit 1; echo "whole: passed"

# --- The console's form (docs/console.md): a program that carries the image's files and puts
# the kernel in place of the one running. With a probe inside it as the first program, it's
# what's tried in the emulator under Sony's BIOS: scripts/probe <name> --handover.
# What it carries is the image without what only the emulator's has a use for: the cards'
# module, the screens' controller module, and the first program's history and screens, none
# of which is used where the IOP was running first. That's what an image made for a console
# has too, and with them the image doesn't fit under where programs' libraries write
# (console/takeover.c).
CARRIED_PIECES := $(filter-out MCMAN=mcman OSDPAD=pad,$(ROM_PIECES))
build/console/tabula.bin: build/tabula.bin build/osdsys-plain.elf
	@mkdir -p build/console
	tools/mkrom -o $@ RESET=build/reset.bin ROMVER=build/romver KERNEL=build/kernel.bin \
	    IOPCORE=build/iopcore.bin EELOAD=build/eeload.elf OSDSYS=build/osdsys-plain.elf \
	    $(foreach piece,$(CARRIED_PIECES),$(firstword $(subst =, ,$(piece)))=build/modules/$(lastword $(subst =, ,$(piece))).irx)
build/console/image.bin: build/console/tabula.bin
	@mkdir -p build/console
	python3 -c "import sys; d = open('$<', 'rb').read().rstrip(b'\0'); open('$@', 'wb').write(d + bytes(-len(d) % 16))"
HANDOVER := console/start.S console/takeover.c console/console.ld ee/handover.h ee/cache.S build/console/image.bin
build/console/tabula-%.elf: $(HANDOVER) build/probes/%.elf
	scripts/ps2dev sh -c "$(CC) $(CFLAGS) $(LDFLAGS) -T console/console.ld -DFIRST='\"build/probes/$*.elf\"' \
	    -DFIRST_NAME='\"host:$*.elf\"' console/start.S console/takeover.c ee/cache.S -o $@"

# The hand-over whose first program is Tabula's OSDSYS, which starts the disc's: a game over
# Tabula's kernel with Sony's IOP, for the emulator (docs/history/console-iop.md, stage B).
build/console/tabula-disc.elf: $(HANDOVER) build/osdsys-plain.elf
	scripts/ps2dev sh -c "$(CC) $(CFLAGS) $(LDFLAGS) -T console/console.ld -DFIRST='\"build/osdsys-plain.elf\"' \
	    -DFIRST_NAME='\"rom0:OSDSYS\"' console/start.S console/takeover.c ee/cache.S -o $@"

# For the console itself, where a stop is silent: the same with a colour on the screen at each
# stage passed, and TABULA.ELF, whose first program is ps2mcp's loader as it lies in memory
# there, started by its entry as it starts itself again. Its addresses are read from
# ps2mcp's own build, which has to be the one the console is running.
build/console/coloured-%.elf: $(HANDOVER) build/probes/%.elf
	scripts/ps2dev sh -c "$(CC) $(CFLAGS) $(LDFLAGS) -T console/console.ld -DCOLOURS -DFIRST='\"build/probes/$*.elf\"' \
	    -DFIRST_NAME='\"host:$*.elf\"' console/start.S console/takeover.c ee/cache.S -o $@"
PS2MCP_LOADER ?= ../ps2mcp/build/console/ps2mcp.elf
LOADER_ENTRY = $(shell tools/elfsym $(PS2MCP_LOADER))
LOADER_GP = $(shell tools/elfsym $(PS2MCP_LOADER) _gp)
# PLAIN.ELF is the same with no colours and no trace: the kernel as it is everywhere else.
# SHORT.ELF has the colours and the trace with the short way for system calls left on.
# All three have the kernel watch ps2mcp's flags: two for "stop" and "start again", which
# bring the loader back, and one for a reboot (ee/watch.c).
build/TABULA.ELF: SHOWN = -DCOLOURS -DWATCH=0x300 -DREBOOT=0x800
build/SHORT.ELF: SHOWN = -DCOLOURS -DSHORT_CALLS -DWATCH=0x300 -DREBOOT=0x800
build/PLAIN.ELF: SHOWN = -DWATCH=0x300 -DREBOOT=0x800
build/TABULA.ELF build/PLAIN.ELF build/SHORT.ELF: $(HANDOVER) $(PS2MCP_LOADER) tools/elfsym
	scripts/ps2dev sh -c "$(CC) $(CFLAGS) $(LDFLAGS) -T console/console.ld $(SHOWN) \
	    -DFIRST_ENTRY=$(LOADER_ENTRY) -DFIRST_GP=$(LOADER_GP) \
	    -DFIRST_NAME='\"ps2mcp\"' console/start.S console/takeover.c ee/cache.S -o $@"

# The start state: what a program finds, and what it finds after one that left its marks
# (docs/start-state.md), on Tabula's image and handed over.
startstate: build/tabula.bin
	scripts/start-state-test

# The IOP's hand-over (docs/history/iop-handover.md): the image the module carries, which is the
# core and the pieces' files and nothing of the EE's, and the module around it. The one
# for the emulator's rehearsal has the core print to the emulator's port and raise no flag;
# IOPOVER.IRX, for a console through ps2mcp, has it silent and raise ps2mcp's "start again".
build/console/carried.bin: build/iopcore.bin tools/mkrom $(PIECE_FILES) build/flags
	@mkdir -p build/console
	tools/mkrom --modules -o $@ IOPCORE=build/iopcore.bin \
	    $(foreach piece,$(ROM_PIECES),$(firstword $(subst =, ,$(piece)))=build/modules/$(lastword $(subst =, ,$(piece))).irx)

IOPOVER := build/console/carried.bin $(wildcard console/iopover/*) iop/handed.h iop/again.h iop/notes.h scripts/build-iopover
build/console/iopover-emulator.irx: $(IOPOVER)
	scripts/ps2dev scripts/build-iopover $@ 0 1
build/console/iopover-emulator-flag.irx: $(IOPOVER)
	scripts/ps2dev scripts/build-iopover $@ 0x200 1
build/console/IOPOVER.IRX: $(IOPOVER)
	scripts/ps2dev scripts/build-iopover $@ 0x200 0

# Every module test on a core that was handed the IOP under Sony's BIOS, by the hand-over's
# module, and restarted once from the image it carries (docs/history/iop-handover.md). SONY names
# the BIOS; it's the one Tabula is held to, 2.00, unless given. And ps2mcp's own loader, as
# it's built beside this folder, started on such a core (scripts/iop-handover-test).
SONY ?= ../project-emotion/bios/SCPH-70011_BIOS_USA_200.BIN
iophandover: build/tabula.bin
	@for test in $(sort $(notdir $(patsubst %/,%,$(wildcard tests/modules/*/)))); do \
	    scripts/module-test $$test --bios $(SONY) --handover || exit 1; done; \
	    if [ -e ../ps2mcp/build/console/ps2mcp.elf ]; then scripts/iop-handover-test --bios $(SONY) || exit 1; \
	    else echo "iophandover: ps2mcp's loader isn't built beside this folder, so its start on the core wasn't tried"; fi; \
	    echo "iophandover: passed"

handover:
	@for probe in $(TESTS) sifdma file tty; do scripts/probe $$probe --handover || exit 1; done; \
	    echo "handover: passed"

# What's built goes; the emulator's kept runs stay (scripts/kept-run), since the half of them
# under Sony's BIOS takes over half an hour to make again and hangs on nothing built here.
clean:
	find build -mindepth 1 -maxdepth 1 ! -name kept-runs -exec rm -rf {} +

# The kernel's reboot, by the call and by the watch (docs/ee-kernel/reboot.md).
reboot: build/tabula.bin
	@scripts/reboot-test

.PHONY: all check test whole handover iophandover startstate reboot sony clean

# --- The kernel probes: ordinary programs, started and printing by PS2SDK, that make the
# kernel's calls by number. scripts/probe runs them.
# The entry probe starts at its own first instruction, ahead of PS2SDK's.
EXTRA_entry := -Wl,-e,probe_entry
PROBES := $(patsubst probes/%.c,build/probes/%.elf,$(wildcard probes/*.c))
probes: $(PROBES)
build/probes/%.elf: probes/%.c probes/probe.h probes/registers.h probes/everycall.h
	@mkdir -p build/probes
	scripts/ps2dev sh -c "$(CC) -O2 -G0 -Wall -D_EE -I\$$PS2SDK/ee/include \
	    -I\$$PS2SDK/common/include -T\$$PS2SDK/ee/startup/linkfile -L\$$PS2SDK/ee/lib \
	    -Wl,-zmax-page-size=128 $(EXTRA_$*) $< -o $@ -lkernel"
build/probes/trace/%.elf: probes/%.c probes/probe.h
	@mkdir -p build/probes/trace
	scripts/ps2dev sh -c "$(CC) -O2 -G0 -Wall -D_EE -DPROBE_TRACE -I\$$PS2SDK/ee/include \
	    -I\$$PS2SDK/common/include -T\$$PS2SDK/ee/startup/linkfile -L\$$PS2SDK/ee/lib \
	    -Wl,-zmax-page-size=128 $(EXTRA_$*) $< -o $@ -lkernel"
# A probe that prints by the EE's serial port, and the image that holds it as its OSDSYS, which
# Tabula's kernel loads and starts: scripts/probe <name> --tabula runs it.
build/probes/serial/%.elf: probes/%.c probes/probe.h probes/everycall.h
	@mkdir -p build/probes/serial
	scripts/ps2dev sh -c "$(CC) -O2 -G0 -Wall -D_EE -DPROBE_SERIAL -I\$$PS2SDK/ee/include \
	    -I\$$PS2SDK/common/include -T\$$PS2SDK/ee/startup/linkfile -L\$$PS2SDK/ee/lib \
	    -Wl,-zmax-page-size=128 $(EXTRA_$*) $< -o $@ -lkernel"
build/tabula-%.bin: build/reset.bin build/kernel.bin build/iopcore.bin build/eeload.elf build/romver build/probes/serial/%.elf tools/mkrom
	tools/mkrom -o $@ RESET=build/reset.bin ROMVER=build/romver KERNEL=build/kernel.bin \
	    IOPCORE=build/iopcore.bin EELOAD=build/eeload.elf OSDSYS=build/probes/serial/$*.elf

build/functions/tabula-%.bin: build/reset.bin build/functions/kernel.bin build/iopcore.bin build/eeload.elf build/romver build/probes/serial/%.elf tools/mkrom
	tools/mkrom -o $@ RESET=build/reset.bin ROMVER=build/romver KERNEL=build/functions/kernel.bin \
	    IOPCORE=build/iopcore.bin EELOAD=build/eeload.elf OSDSYS=build/probes/serial/$*.elf

# The same with the probe as it's built for a console: it starts and prints through the IOP.
build/whole/tabula-%.bin: build/reset.bin build/kernel.bin build/iopcore.bin build/eeload.elf build/romver build/probes/%.elf tools/mkrom
	@mkdir -p build/whole
	tools/mkrom -o $@ RESET=build/reset.bin ROMVER=build/romver KERNEL=build/kernel.bin \
	    IOPCORE=build/iopcore.bin EELOAD=build/eeload.elf OSDSYS=build/probes/$*.elf
.PRECIOUS: build/probes/serial/%.elf
.PHONY: probes
