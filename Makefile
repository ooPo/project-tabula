# Builds build/tabula.bin, the ROM image. The compiler and the linker run in the ps2dev
# container (scripts/ps2dev); the image is packed here (tools/mkrom).
#
#   make          the image
#   make check    boots it in Project Emotion's emulator and looks for the kernel's first line
#   make test     asks Tabula's kernel what the probes asked a console's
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

KERNEL := ee/start.S ee/exception.S $(wildcard ee/*.c)
build/kernel.bin: $(KERNEL) ee/kernel.h ee/kernel.ld
	@mkdir -p build
	scripts/ps2dev sh -c "$(CC) $(CFLAGS) $(LDFLAGS) -T ee/kernel.ld $(KERNEL) \
	    -o build/kernel.elf && $(OBJCOPY) -O binary build/kernel.elf $@"

build/tabula.bin: build/reset.bin build/kernel.bin tools/mkrom
	tools/mkrom -o $@ RESET=build/reset.bin KERNEL=build/kernel.bin

# A tenth of a second of the EE's time is far more than the reset and the first line take.
check: build/tabula.bin
	@$(EMULATOR) --bios build/tabula.bin --software-gs --iop-console-port 30000000 2>&1 \
	    | grep -a "tabula:" | tee build/check.log
	@grep -q "the EE's kernel is up" build/check.log \
	    && grep -q "the IOP's reset is reached" build/check.log && echo "check: passed" \
	    || { echo "check: a processor's line didn't come"; exit 1; }

# Asks Tabula's kernel what each probe asked a console's (tests/results).
TESTS := sema thread thread2 thread3 setsyscall start intc dmac exec tlb alarm vsync display vparam modes sif
test: build/tabula.bin
	@for probe in $(TESTS); do scripts/probe $$probe --tabula || exit 1; done; echo "test: passed"

clean:
	rm -rf build

.PHONY: all check test clean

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
# A probe that prints by the EE's serial port, and the image that holds it as its PROGRAM, which
# Tabula's kernel loads and starts: scripts/probe <name> --tabula runs it.
build/probes/serial/%.elf: probes/%.c probes/probe.h
	@mkdir -p build/probes/serial
	scripts/ps2dev sh -c "$(CC) -O2 -G0 -Wall -D_EE -DPROBE_SERIAL -I\$$PS2SDK/ee/include \
	    -I\$$PS2SDK/common/include -T\$$PS2SDK/ee/startup/linkfile -L\$$PS2SDK/ee/lib \
	    -Wl,-zmax-page-size=128 $(EXTRA_$*) $< -o $@ -lkernel"
build/tabula-%.bin: build/reset.bin build/kernel.bin build/probes/serial/%.elf tools/mkrom
	tools/mkrom -o $@ RESET=build/reset.bin KERNEL=build/kernel.bin PROGRAM=build/probes/serial/$*.elf
.PRECIOUS: build/probes/serial/%.elf
.PHONY: probes
