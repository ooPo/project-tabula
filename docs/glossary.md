# Glossary

The pages here use plain words where the PlayStation 2's own names are opaque, and say
the same thing the same way each time. This is what each means, with the name used
elsewhere.

## The machine

| Here | What it is |
|---|---|
| **The EE** | The Emotion Engine, the main processor, a MIPS R5900 with 32 MB of memory. Games run on it |
| **The IOP** | The input/output processor, a MIPS R3000 with 2 MB of memory. It runs the drivers for the disc, the pads, the cards, sound and the network, as modules |
| **The link** | SIF, the channel between the two processors: DMA transfers each way, a few shared registers, and an interrupt on each side |
| **A command, a call** | The two layers above the link's transfers: a command is a small packet a handler takes (SIFCMD), and a call is a request to a numbered server on the other processor that's answered (SIF RPC) |
| **The GS, the VIFs, the GIF, the IPU** | The graphics chip and the EE's units that feed it and decode pictures. Tabula only sets their state before a program starts |
| **`rom0:`** | The ROM's files, by name, as the IOP's file service gives them |

## Sony's BIOS

| Here | What it is |
|---|---|
| **The kernel** | The EE's part of the BIOS: it's copied from the ROM into memory at a reset, and programs reach it by system calls with a number |
| **A module** | A program for the IOP, in a file (an IRX). It names the libraries it calls and may offer a library of its own |
| **A library, an export, an import** | A table of functions a module offers under a name of up to eight letters; each function is an export, known by its place in the table. A module's list of the ones it calls is its imports |
| **The boot list** | The list of module names the IOP's start loads, in order (the ROM's `IOPBTCONF`) |
| **EELOAD** | The ROM's program that loads another from a file, for LoadExecPS2 |
| **OSDSYS** | The ROM's first program: Sony's is the browser and settings, Tabula's starts the disc's program |
| **UDNL** | The ROM's module that restarts the IOP, with an image of modules if one is named |
| **An image of modules** | A file in the ROM's format holding newer modules (an `IOPRP` image). A game restarts the IOP with one from its disc, and each module in it takes the place of the ROM's of the same name |
| **A restart** | Of the IOP alone: every module there is cleared and the boot list is run again. A program asks for one by a command on the link |

## Tabula

| Here | What it is |
|---|---|
| **The image** | `build/tabula.bin`, the 4 MB ROM file an emulator is given as its BIOS |
| **The core** | Tabula's IOP kernel, one program in place of the modules Sony's start loads: the loader, memory, threads, interrupts, files, the link, and the drivers a game needs before it brings its own |
| **The pieces, the module files** | Thirteen small modules in the image under Sony's names, for a game whose image brings its own loader and so replaces the core: it takes from the ROM only the names its image leaves out |
| **The starter** | What starts an image's own memory manager and loader in the core's place |
| **The hand-over** | Putting Tabula's kernel in memory in place of Sony's on a running console, by an ordinary program |
| **The watch** | The kernel's look, twice a second, at the bits ps2mcp raises to ask for its loader back |
| **The start state** | The state every program finds the hardware in, kept in a table |

## How a fact was come by

| Here | What it means |
|---|---|
| **Measured** | A console answered, asked by a program kept here: an SCPH-30001 with BIOS 1.10 for every record up to 2026-12-24, an unmodified SCPH-70011 with BIOS 2.00 for what's asked after, each record saying which |
| **Watched** | Seen in Project Emotion's emulator running Sony's BIOS 1.10 or 1.60. Weaker than measured |
| **A probe** | A small EE program that asks a kernel what its calls do and prints the answers (`probes/`) |
| **A record** | The kept answers a probe or a test got from Sony's, which Tabula is held to |
| **The census** | What ten games and Project Emotion's probes were counted asking of Sony's BIOS: the extent of what Tabula has to answer |
| **Nobody's** | Of a disc, an image or a module made here for a test, with nothing of Sony's or a game's in it |

## The relatives

| | |
|---|---|
| **Project Emotion** | The emulator everything here runs in first, and the hardware measurements it's held to |
| **ps2mcp** | The tool that runs programs on a console from a computer and reads its memory. Its loader is its part on the EE; its module is its part on the IOP |
| **PS2SDK** | The open toolchain's libraries and modules. Its compiler builds Tabula; its public headers are read as documentation; none of its code is in the kernel or the core |
