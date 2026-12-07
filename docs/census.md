# Census

Written by `scripts/census` on 2026-12-07. Don't edit it by hand: run the script again.

What programs ask of Sony's BIOS, counted in Project Emotion's emulator as it runs them under BIOS `0160AC20020207`: 10 games (disgaea, ffx, gt4, jak, katamari, okami, sonic, sotc, tekken5, ttt), each from its boot through the scenes Project Emotion's recipes reach, and 83 of its probe programs, each from when it starts. It's the extent of what Tabula has to answer, as far as these programs show it, and nothing here says what any call does.

A game's count begins at the reset, so it holds what the BIOS's own programs ask on the way to the game, the browser and the logo among them, and those count here as programs: what all ten games show and no probe does may be theirs and not a game's. A game not run here may ask for more, and so may a part of these games that wasn't reached. The probes are counted as the emulator starts them, with no loader: on a console they start under ps2link, which asks for more of its own.

## The EE's system calls

73 numbers, as `$v1` holds them at the `syscall`: negative for the forms made with interrupts off. The names are PS2SDK's for the numbers, from memory. A caller is a program, the kernel itself, or the code the kernel keeps under the first megabyte and runs in a program's place.

| Number | Name | Games | Probes | Calls | Made by |
|---|---|---|---|---|---|
| 2 (0x02) | SetGsCrt | all 10 | 11 | 57 | a program |
| -5 (0x05) | the interrupt path's return | all 10 | all 83 | 1,767,836 | the kernel's code under 1 MB |
| 6 (0x06) | LoadExecPS2 | all 10 | none | 21 | a program |
| 7 (0x07) | ExecPS2 | all 10 | none | 42 | the kernel's code under 1 MB, a program |
| 11 (0x0B) |  | 1: gt4 | none | 16 | a program |
| 13 (0x0D) |  | 1: sotc | none | 3 | a program |
| 14 (0x0E) |  | 1: sotc | none | 9 | a program |
| 16 (0x10) | AddIntcHandler | all 10 | all 83 | 150 | a program |
| 17 (0x11) | RemoveIntcHandler | 2: gt4, sonic | 1: ee-probe | 17 | a program |
| 18 (0x12) | AddDmacHandler | all 10 | all 83 | 5,289 | the kernel's code under 1 MB, a program |
| 19 (0x13) | RemoveDmacHandler | all 10 | 1: ee-probe | 5,179 | the kernel's code under 1 MB, a program |
| 20 (0x14) | EnableIntc | all 10 | all 83 | 930 | a program |
| 21 (0x15) | DisableIntc | all 10 | 1: ee-probe | 64 | a program |
| 22 (0x16) | EnableDmac | all 10 | all 83 | 14,161 | the kernel's code under 1 MB, a program |
| 23 (0x17) | DisableDmac | all 10 | 1: ee-probe | 8,943 | the kernel's code under 1 MB, a program |
| -27 (0x1B) | iDisableIntc | 1: gt4 | none | 790 | a program |
| -29 (0x1D) | iDisableDmac | 1: ttt | none | 5,130 | a program |
| 32 (0x20) | CreateThread | all 10 | all 83 | 254 | a program |
| 33 (0x21) | DeleteThread | 4: gt4, okami, sonic, sotc | none | 10 | a program |
| 34 (0x22) | StartThread | all 10 | all 83 | 245 | a program |
| 36 (0x24) | ExitDeleteThread | 4: gt4, jak, okami, sotc | none | 18 | a program |
| 37 (0x25) | TerminateThread | 4: gt4, okami, sonic, sotc | none | 10 | a program |
| 41 (0x29) | ChangeThreadPriority | all 10 | all 83 | 5,305,829 | a program |
| 47 (0x2F) | GetThreadId | all 10 | all 83 | 18,620,234 | a program |
| -47 (0x2F) | GetThreadId | all 10 | none | 63,618 | a program |
| 48 (0x30) | ReferThreadStatus | all 10 | none | 3,412,787 | a program |
| -49 (0x31) | iReferThreadStatus | 1: okami | none | 19,592 | a program |
| 50 (0x32) | SleepThread | all 10 | all 83 | 228,635 | a program |
| 51 (0x33) | WakeupThread | all 10 | none | 165,644 | a program |
| -52 (0x34) | iWakeupThread | all 10 | none | 62,830 | a program |
| 53 (0x35) | CancelWakeupThread | all 10 | none | 32,977 | a program |
| 55 (0x37) | SuspendThread | 1: okami | none | 1,696,710 | a program |
| 57 (0x39) | ResumeThread | 1: okami | none | 1,696,708 | a program |
| 60 (0x3C) | InitMainThread | all 10 | all 83 | 156 | the kernel's code under 1 MB, a program |
| 61 (0x3D) | InitHeap | all 10 | all 83 | 156 | the kernel's code under 1 MB, a program |
| 62 (0x3E) | EndOfHeap | all 10 | all 83 | 704 | a program |
| 64 (0x40) | CreateSema | all 10 | all 83 | 249,987 | the kernel's code under 1 MB, a program |
| 65 (0x41) | DeleteSema | all 10 | all 83 | 247,762 | the kernel's code under 1 MB, a program |
| 66 (0x42) | SignalSema | all 10 | all 83 | 11,090,711 | a program |
| -67 (0x43) | iSignalSema | all 10 | all 83 | 476,021 | the kernel's code under 1 MB, a program |
| 68 (0x44) | WaitSema | all 10 | all 83 | 11,521,793 | the kernel's code under 1 MB, a program |
| 69 (0x45) | PollSema | all 10 | none | 535,609 | a program |
| -70 (0x46) | iPollSema | all 10 | none | 5,230 | a program |
| 71 (0x47) | ReferSemaStatus | 3: ffx, jak, tekken5 | none | 45,183 | a program |
| -72 (0x48) | iReferSemaStatus | all 10 | none | 7,692 | a program |
| 74 (0x4A) | SetOsdConfigParam | all 10 | all 83 | 196 | a program |
| 75 (0x4B) | GetOsdConfigParam | all 10 | all 83 | 387 | a program |
| 79 (0x4F) | SetGsVParam | all 10 | none | 20 | a program |
| 86 (0x56) |  | 2: gt4, sonic | none | 96 | a program |
| 90 (0x5A) |  | 9 | all 83 | 295 | a program |
| 91 (0x5B) |  | 9 | all 83 | 1,122 | a program |
| 100 (0x64) | FlushCache | all 10 | all 83 | 1,101,402 | the kernel's code under 1 MB, a program |
| 107 (0x6B) | SifStopDma | all 10 | none | 43 | the kernel's code under 1 MB, a program |
| 110 (0x6E) | SetOsdConfigParam2 | all 10 | none | 10 | a program |
| 111 (0x6F) | GetOsdConfigParam2 | all 10 | none | 15 | a program |
| 112 (0x70) | GsGetIMR | 3: ffx, sonic, sotc | none | 4,128 | a program |
| -112 (0x70) | GsGetIMR | 1: sotc | none | 4,054 | a program |
| 113 (0x71) | GsPutIMR | all 10 | 11 | 2,174 | a program |
| -113 (0x71) | GsPutIMR | 1: sotc | none | 4,054 | a program |
| 115 (0x73) | SetVSyncFlag | 2: okami, sonic | none | 3,749 | a program |
| 116 (0x74) | SetSyscall | 9 | all 83 | 1,435 | a program |
| 118 (0x76) | SifDmaStat | all 10 | none | 126,612 | a program |
| 119 (0x77) | SifSetDma | all 10 | all 83 | 291,411 | the kernel's code under 1 MB, a program |
| -119 (0x77) | SifSetDma | all 10 | all 83 | 30,326 | a program |
| 120 (0x78) | SifSetDChain | all 10 | none | 43 | the kernel's code under 1 MB, a program |
| -120 (0x78) | SifSetDChain | all 10 | all 83 | 178,323 | the kernel's code under 1 MB, a program |
| 121 (0x79) | SifSetReg | all 10 | none | 353 | the kernel's code under 1 MB, a program |
| 122 (0x7A) | SifGetReg | all 10 | all 83 | 38,781,853 | the kernel's code under 1 MB, a program |
| 124 (0x7C) | Deci2Call | all 10 | none | 99 | a program |
| 127 (0x7F) | GetMemorySize | 2: gt4, sonic | none | 2 | a program |
| 131 (0x83) |  | 8 | none | 20 | a program |
| 252 (0xFC) |  | 1: gt4 | none | 3 | a program |
| 253 (0xFD) |  | 1: gt4 | none | 3 | a program |

Of the 73, 73 are made in a game and 34 in a probe. Without a name here: 11, 13, 14, 86, 90, 91, 131, 252, 253.

### The numbers SetSyscall replaces

A program that calls SetSyscall puts a handler of its own under a number, and the kernel has to take it.

| Number | Name | Games | Probes | Made by |
|---|---|---|---|---|
| 8 (0x08) |  | 9 | all 83 | a program |
| 84 (0x54) |  | 8 | none | a program |
| 85 (0x55) |  | 8 | all 83 | a program |
| 86 (0x56) |  | 8 | all 83 | a program |
| 87 (0x57) |  | 8 | all 83 | a program |
| 88 (0x58) |  | 8 | all 83 | a program |
| 89 (0x59) |  | 8 | all 83 | a program |
| 90 (0x5A) |  | 9 | all 83 | a program |
| 91 (0x5B) |  | 9 | all 83 | a program |
| 131 (0x83) |  | 8 | none | a program |
| 252 (0xFC) |  | 9 | all 83 | a program |
| 253 (0xFD) |  | 9 | all 83 | a program |
| 254 (0xFE) |  | 9 | all 83 | a program |
| 255 (0xFF) |  | 9 | all 83 | a program |
| 300 (0x12C) |  | 9 | all 83 | a program |

## The IOP's exports that programs' own modules call

Calls through an import by a module that isn't one of the ROM's: these are the exports a game's modules are linked against, which Tabula's core has to have for them. By library and version, each export by its number, with how many of the games call it in brackets: (0) is one that only probes call.

| Library | Version | Games | Probes | Exports called, with the games that call each |
|---|---|---|---|---|
| `cdvdman` | 1.1 | all 10 | 4: iop-disc, iop-drive, iop-dvd, iop-toc | 4 (10), 5 (0), 6 (6), 7 (1), 8 (10), 9 (0), 10 (3), 11 (9), 12 (5), 13 (5), 14 (1), 15 (0), 24 (6), 28 (5), 37 (3), 38 (1), 39 (1), 44 (2), 46 (1), 47 (10), 49 (1), 50 (10), 61 (1), 62 (1), 63 (6), 75 (10), 78 (1), 83 (1), 84 (4), 114 (3) |
| `dbcman` | 1.2 | 2: gt4, sotc | none | 4 (2), 6 (2), 8 (2), 9 (1) |
| `dmacman` | 1.2 | 9 | none | 4 (9), 6 (9), 8 (9), 9 (9), 14 (9), 15 (9), 28 (8), 32 (8), 33 (9), 34 (9), 35 (2) |
| `filectrl` | 1.1 | 1: katamari | none | 4 (1), 6 (1), 7 (1), 8 (1) |
| `heaplib` | 1.1 | 9 | none | 4 (9), 6 (9), 7 (6), 8 (1) |
| `inet` | 1.1 | 1: gt4 | none | 24 (1), 39 (1) |
| `intrman` | 1.2 | all 10 | 12 | 4 (10), 5 (10), 6 (10), 7 (10), 8 (1), 9 (10), 14 (9), 17 (10), 18 (10), 23 (9), 28 (9), 30 (9) |
| `ioman` | 1.1 | none | 15 | 4 (0), 5 (0), 6 (0), 7 (0) |
| `ioman` | 1.4 | 9 | none | 4 (9), 5 (9), 6 (7), 7 (9), 8 (9), 16 (2), 20 (9), 21 (9), 31 (9) |
| `libpdi` | 4.1 | 1: gt4 | none | 11 (1), 13 (1), 14 (1), 15 (1), 16 (1), 22 (1), 23 (1), 26 (1), 27 (1), 31 (1), 32 (1), 33 (1), 34 (1), 35 (1), 37 (1), 38 (1), 39 (1), 40 (1), 42 (1), 45 (1), 61 (1), 62 (1), 63 (1), 64 (1), 68 (1), 69 (1), 70 (1), 72 (1), 73 (1), 75 (1), 78 (1), 79 (1), 80 (1), 81 (1), 84 (1), 85 (1), 86 (1), 87 (1), 89 (1), 93 (1), 96 (1), 103 (1), 104 (1), 106 (1) |
| `libsd` | 1.4 | 1: ffx | none | 4 (1), 5 (1), 6 (1), 7 (1), 8 (1), 9 (1), 10 (1), 11 (1), 17 (1), 18 (1), 19 (1), 20 (1), 23 (1), 24 (1), 25 (1), 26 (1), 28 (1) |
| `libsd` | 1.5 | 8 | none | 4 (8), 5 (8), 6 (6), 7 (6), 8 (4), 9 (6), 10 (4), 11 (7), 13 (1), 17 (8), 18 (4), 19 (4), 20 (4), 23 (7), 24 (1), 25 (2), 26 (7), 27 (2), 28 (1), 30 (1) |
| `loadcore` | 1.1 | 1: ttt | none | 5 (1), 6 (1), 12 (1) |
| `loadcore` | 1.2 | 1: ffx | none | 6 (1) |
| `loadcore` | 1.3 | 9 | none | 3 (8), 4 (9), 5 (9), 6 (9), 8 (9), 9 (1), 10 (9), 11 (8), 12 (9), 16 (9), 17 (1), 20 (9), 21 (2), 22 (9), 23 (9), 27 (9) |
| `mcman` | 2.6 | 1: ffx | none | 21 (1), 22 (1), 24 (1), 37 (1), 38 (1), 39 (1), 42 (1), 53 (1) |
| `mcman` | 2.7 | 4: disgaea, gt4, katamari, tekken5 | none | 6 (1), 7 (1), 8 (1), 9 (1), 12 (3), 21 (3), 22 (3), 24 (4), 26 (1), 37 (4), 38 (3), 39 (3), 42 (4), 53 (4) |
| `mcman` | 2.8 | 3: jak, okami, sonic | none | 12 (3), 21 (3), 22 (3), 23 (1), 24 (3), 37 (3), 38 (3), 39 (3), 42 (3), 53 (3), 62 (3) |
| `modhsyn` | 1.4 | 1: katamari | none | 4 (1), 5 (1), 6 (1), 8 (1), 10 (1), 15 (1), 18 (1) |
| `modload` | 1.3 | 1: ffx | none | 13 (1) |
| `modload` | 1.5 | 1: ffx | none | 7 (1), 15 (1) |
| `modload` | 1.6 | 3: disgaea, jak, sonic | none | 8 (1), 10 (1), 13 (3) |
| `modload` | 1.7 | 7 | none | 7 (3), 8 (6), 10 (6), 13 (4), 15 (3), 16 (1), 22 (1) |
| `modmidi` | 1.5 | 1: katamari | none | 4 (1), 5 (1), 6 (1), 14 (1), 15 (1), 16 (1) |
| `modmsin` | 1.1 | 1: katamari | none | 7 (1), 9 (1) |
| `msifrpc` | 1.2 | 1: gt4 | none | 4 (1), 17 (1) |
| `pdicdvd` | 1.11 | 1: gt4 | none | 11 (1), 12 (1), 13 (1), 17 (1) |
| `pdispu2` | 1.12 | 1: gt4 | none | 4 (1), 7 (1), 9 (1), 10 (1), 13 (1), 35 (1), 41 (1), 43 (1), 44 (1), 48 (1), 50 (1), 51 (1), 52 (1), 55 (1), 58 (1) |
| `secrman` | 1.3 | 9 | none | 4 (9), 5 (9), 6 (8) |
| `sifcmd` | 1.1 | all 10 | none | 4 (2), 6 (1), 8 (2), 10 (3), 12 (4), 13 (7), 14 (10), 15 (5), 16 (1), 17 (10), 18 (1), 19 (10), 20 (2), 21 (2), 22 (10), 23 (4) |
| `sifman` | 1.1 | all 10 | none | 2 (2), 5 (9), 6 (9), 7 (9), 8 (10), 22 (9), 24 (9), 27 (9), 29 (10), 32 (5) |
| `sio2d` | 2.3 | 2: gt4, sotc | none | 6 (2), 9 (2), 12 (1) |
| `sio2man` | 1.1 | none | 3: iop-card, iop-pad, iop-pad-lengths | 23 (0), 25 (0) |
| `sio2man` | 2.3 | 1: ffx | none | 11 (1), 23 (1), 24 (1), 25 (1), 26 (1), 52 (1), 57 (1), 58 (1), 60 (1) |
| `sio2man` | 2.4 | 8 | none | 11 (7), 24 (3), 25 (3), 26 (3), 46 (7), 51 (8), 52 (7), 53 (1), 54 (1), 55 (1), 56 (1), 57 (7), 58 (4), 59 (1), 60 (7), 61 (2), 62 (2), 63 (1) |
| `sio2man` | 2.7 | 3: jak, okami, sonic | none | 24 (3), 25 (3), 26 (3), 57 (3) |
| `stdio` | 1.2 | 1: ttt | 15 | 4 (1) |
| `stdio` | 1.3 | 9 | none | 4 (9) |
| `sysclib` | 1.1 | none | 15 | 11 (0), 14 (0) |
| `sysclib` | 1.2 | 1: ffx | none | 12 (1), 14 (1), 22 (1), 29 (1) |
| `sysclib` | 1.3 | 4: disgaea, ffx, gt4, sotc | none | 8 (2), 12 (4), 14 (2), 17 (2), 18 (2), 19 (1), 22 (2), 23 (2), 25 (2), 27 (2), 29 (2), 30 (2), 36 (2) |
| `sysclib` | 1.4 | 7 | none | 4 (1), 5 (1), 8 (7), 11 (1), 12 (7), 14 (7), 17 (7), 18 (7), 19 (2), 20 (2), 21 (2), 22 (7), 23 (7), 25 (7), 27 (7), 29 (7), 30 (7), 32 (1), 34 (1), 36 (7), 41 (1) |
| `sysmem` | 1.1 | 5 | none | 4 (2), 5 (2), 6 (1), 9 (2), 10 (2), 14 (4) |
| `sysmem` | 1.2 | 7 | none | 3 (7), 4 (7), 5 (7), 6 (7), 7 (4), 8 (1), 9 (7), 10 (7), 14 (3) |
| `thbase` | 1.1 | 3: disgaea, ffx, ttt | 10 | 4 (3), 5 (1), 6 (3), 8 (1), 14 (1), 20 (2), 22 (1), 24 (2), 26 (2), 33 (1), 34 (1), 35 (1), 37 (1), 38 (1), 41 (1) |
| `thbase` | 1.2 | 8 | none | 4 (8), 5 (4), 6 (8), 8 (8), 14 (8), 20 (8), 22 (8), 23 (2), 24 (8), 25 (5), 26 (8), 27 (2), 33 (8), 34 (2), 35 (8), 36 (4), 37 (7), 38 (8), 39 (5), 40 (3), 41 (8), 43 (1) |
| `thevent` | 1.1 | all 10 | none | 4 (9), 5 (2), 6 (9), 7 (9), 8 (10), 9 (7), 10 (10), 11 (9), 13 (8), 14 (8) |
| `thfpool` | 1.1 | 1: tekken5 | none | 4 (1) |
| `thmsgbx` | 1.1 | 6 | none | 4 (6), 5 (5), 6 (6), 8 (6) |
| `thsemap` | 1.1 | all 10 | none | 4 (10), 5 (3), 6 (10), 7 (8), 8 (10), 9 (2) |
| `thvpool` | 1.1 | 1: tekken5 | none | 4 (1), 7 (1), 9 (1) |
| `timrman` | 1.1 | 1: ttt | none | 4 (1), 7 (1), 8 (1), 11 (1), 16 (1) |
| `timrman` | 1.2 | 1: ffx | none | 4 (1), 7 (1), 8 (1), 9 (1), 10 (1), 11 (1), 16 (1), 20 (1), 22 (1), 23 (1) |
| `timrman` | 1.3 | 8 | none | 4 (8), 6 (1), 7 (8), 8 (8), 9 (8), 10 (8), 11 (8), 16 (8), 18 (8), 20 (3), 22 (4), 23 (4), 24 (1) |
| `usbd` | 1.1 | 1: disgaea | none | 4 (1) |
| `usbd` | 1.2 | 2: gt4, sotc | none | 4 (2) |
| `vblank` | 1.1 | 9 | none | 4 (2), 5 (3), 8 (8), 9 (2) |

480 exports of 57 libraries, counting each version. Modules of their own that made a call, by game: disgaea 22, ffx 20, gt4 38, jak 22, katamari 25, okami 24, sonic 21, sotc 24, tekken5 22, ttt 2. A library here that isn't in the ROM is one a game brought and its other modules call.

## The ROM's modules that run

The ROM's own modules that made a call through an import, and so were at work, and in how many of the runs. One that only answers calls and makes none isn't seen. A module with the same imports as another can't be told from it and is listed with it. Tabula replaces these whole, so what they call of each other isn't listed.

| Module | Games | Probes |
|---|---|---|
| `LOADCORE` | all 10 | none |
| `EXCEPMAN` | all 10 | none |
| `INTRMANP` or `INTRMANI` | all 10 | none |
| `SSBUSC` | all 10 | none |
| `TIMEMANP` or `TIMEMANI` | all 10 | 15 |
| `DMACMAN` | all 10 | 15 |
| `SYSCLIB` | all 10 | none |
| `HEAPLIB` | all 10 | none |
| `THREADMAN` | all 10 | all 83 |
| `VBLANK` | all 10 | all 83 |
| `IOMAN` | all 10 | all 83 |
| `MODLOAD` | all 10 | 15 |
| `ROMDRV` | all 10 | all 83 |
| `ADDDRV` | all 10 | none |
| `STDIO` | all 10 | all 83 |
| `SIFMAN` | all 10 | none |
| `SIFINIT` | all 10 | none |
| `EESYNC` | all 10 | none |
| `SIFCMD` | all 10 | all 83 |
| `REBOOT` | all 10 | none |
| `LOADFILE` | all 10 | 15 |
| `RMRESET` | all 10 | none |
| `XLOADFILE` | all 10 | none |
| `SECRMAN` | all 10 | none |
| `SIO2MAN` | all 10 | 15 |
| `EECONF` | all 10 | none |
| `MCMAN` | all 10 | 15 |
| `MCSERV` | none | 15 |
| `CDVDMAN` | all 10 | 3: iop-disc, iop-dvd, iop-toc |
| `CDVDFSV` | all 10 | none |
| `FILEIO` or `XFILEIO` | all 10 | all 83 |
| `CLEARSPU` | all 10 | none |
| `UDNL` | all 10 | none |
| `IGREETING` | all 10 | none |
| `TSIO2MAN` or `XSIO2MAN` | all 10 | none |
| `TPADMAN` | 1: ttt | none |
| `XSIFCMD` | all 10 | none |
| `XCDVDMAN` | all 10 | none |
| `XCDVDFSV` | all 10 | none |
| `XMTAPMAN` | all 10 | none |
| `XMCMAN` | all 10 | none |
| `XMCSERV` | all 10 | none |
| `XPADMAN` | all 10 | none |
| `ATAD` | all 10 | none |
| `OSDSND` | all 10 | none |

Modules in the ROM that made none: `PADMAN`, `TESTSPU`, `LIBSD`, `HDDLOAD`.

## Files asked for by name

Opens on the IOP, which is where a program's opens arrive too. A file in the ROM is listed by its name, which is part of the interface; anywhere else only the device is.

| File in the ROM | Games | Probes |
|---|---|---|
| `rom0:ATAD` | all 10 | none |
| `rom0:EELOADCNF` | all 10 | none |
| `rom0:FNTIMAGE` | all 10 | none |
| `rom0:FONTM` | all 10 | none |
| `rom0:HDDLOAD` | all 10 | none |
| `rom0:ICOIMAGE` | all 10 | none |
| `rom0:MCMAN` | none | 15 |
| `rom0:MCSERV` | none | 15 |
| `rom0:OSDCNF` | all 10 | none |
| `rom0:OSDSND` | all 10 | none |
| `rom0:OSDSYS` | all 10 | none |
| `rom0:PS2LOGO` | all 10 | none |
| `rom0:ROMVER` | all 10 | 3: iop-disc, iop-dvd, iop-toc |
| `rom0:SECRMAN` | 9 | none |
| `rom0:SIO2MAN` | none | 15 |
| `rom0:SNDIMAGE` | all 10 | none |
| `rom0:TEXIMAGE` | all 10 | none |
| `rom0:TZLIST` | all 10 | none |
| `rom0:UDNL` | all 10 | none |
| `rom1:DVDID` | all 10 | none |
| `rom:ROMVER` | none | all 83 |

| Device | Games | Probes | Opens |
|---|---|---|---|
| `cdrom0:` | all 10 | none | 129 |
| `cdrom:` | 1: ttt | none | 7 |
| `host:` | none | 80 | 175 |
| `tty00:` | 1: okami | none | 1 |

## The IOP's jumps from memory into the ROM

The IOP's modules run in main memory, so a jump from there into the ROM is the IOP given back to the ROM's own code, as a restart does (discoveries.md). By the address jumped to and the file of the ROM it's in.

| To | In | Games | Probes | Jumps |
|---|---|---|---|---|
| `0xbfc4a000` | `IOPBOOT`, its start | all 10 | none | 43 |
| `0xbfc4a3a4` | `IOPBOOT`, 0x3a4 in | all 10 | none | 53 |
