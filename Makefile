# Builds build/tabula.bin, the ROM image. The compiler and the linker run in the ps2dev
# container (scripts/ps2dev); the image is packed here (tools/mkrom).
#
#   make          the image
#   make check    boots it in Project Emotion's emulator and looks for the kernel's first line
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

build/kernel.bin: ee/start.S ee/main.c ee/kernel.ld
	@mkdir -p build
	scripts/ps2dev sh -c "$(CC) $(CFLAGS) $(LDFLAGS) -T ee/kernel.ld ee/start.S ee/main.c \
	    -o build/kernel.elf && $(OBJCOPY) -O binary build/kernel.elf $@"

build/tabula.bin: build/reset.bin build/kernel.bin tools/mkrom
	tools/mkrom -o $@ RESET=build/reset.bin KERNEL=build/kernel.bin

# A tenth of a second of the EE's time is far more than the reset and the first line take.
check: build/tabula.bin
	@$(EMULATOR) --bios build/tabula.bin --software-gs 30000000 2>&1 | grep -a "tabula:" \
	    | tee build/check.log
	@grep -q "the EE's kernel is up" build/check.log && echo "check: passed" \
	    || { echo "check: the kernel's line didn't come"; exit 1; }

clean:
	rm -rf build

.PHONY: all check clean

# --- The kernel probes: ordinary programs, started and printing by PS2SDK, that make the
# kernel's calls by number. scripts/probe runs them.
# The entry probe starts at its own first instruction, ahead of PS2SDK's.
EXTRA_entry := -Wl,-e,probe_entry
PROBES := $(patsubst probes/%.c,build/probes/%.elf,$(wildcard probes/*.c))
probes: $(PROBES)
build/probes/%.elf: probes/%.c probes/probe.h
	@mkdir -p build/probes
	scripts/ps2dev sh -c "$(CC) -O2 -G0 -Wall -D_EE -I\$$PS2SDK/ee/include \
	    -I\$$PS2SDK/common/include -T\$$PS2SDK/ee/startup/linkfile -L\$$PS2SDK/ee/lib \
	    -Wl,-zmax-page-size=128 $(EXTRA_$*) $< -o $@ -lkernel"
build/probes/trace/%.elf: probes/%.c probes/probe.h
	@mkdir -p build/probes/trace
	scripts/ps2dev sh -c "$(CC) -O2 -G0 -Wall -D_EE -DPROBE_TRACE -I\$$PS2SDK/ee/include \
	    -I\$$PS2SDK/common/include -T\$$PS2SDK/ee/startup/linkfile -L\$$PS2SDK/ee/lib \
	    -Wl,-zmax-page-size=128 $(EXTRA_$*) $< -o $@ -lkernel"
.PHONY: probes
