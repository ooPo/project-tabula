# The kernel's calls, every number

Each of the kernel's call numbers: what Sony's BIOS 2.00 has behind it, and what Tabula's
kernel does. The families' own pages say what each call does and how that was come by;
this is the list, and how far along it is.

**State, 2026-12-30:** of the 118 numbers Sony's 2.00 kernel answers itself, Tabula's
answers 116, and 2 are left out on purpose. Four more that Tabula answers, the alarms as libraries
make them, are numbers a library gives its own functions for. **The aim, Naomi's of
that day, is every call Sony's answers that can be watched safely,** with the ones left
out named and why. The threads' ten, nine small ones, the interrupts' and timer's eight and four that count
six for the processor's Config, four with little to them and the last four, which set the
machine or a program going again, were taken that day. The two left out are KSeg0
and ResumeIntrDispatch. Sony's own four alarms, which stop the machine or never ring, Tabula
answers with alarms that work: a choice of its own. None is left to watch.

**Held by:** `make check`: the numbers this page says are answered are the ones the
kernel has rows for (`struct Call`, `ee/kernel.h`), and no others.

## How the list was come by

*Watched, 2026-12-30,* in Project Emotion's emulator under BIOS 2.00, an SCPH-70011's
(`experiments/2026-12-30/calltable`): the kernel's table is 256 places, a function for
each number, and it was read from a picture of memory as a program of PS2SDK's finished.
Only whose each function is was kept, and which numbers share one.

- **117 numbers have a function of Sony's own in the table,** of the 136 from 0 to 0x87. Thirty of them share one with another
  number, in fifteen pairs: a call and its form for a handler, mostly.
- **Eight have a function a program's library put there** as it started, over whatever
  Sony's had: seven of PS2SDK's, the TLB's and one of its alarms' own, and one in the
  program's memory. What Sony's own kernel has behind those wasn't seen. 252 to 255, the
  alarms as libraries make them, are four more of the library's, beyond Sony's 136.
- **Eleven have nothing in the table:** Sony's kernel gives them one function that isn't
  a call, or none.
- **One of those eleven Sony's answers all the same, before it looks in the table:**
  Deci2Call, 0x7C. *Watched* (`around.c` there): with a function of the program's put in
  the table for 0x7C by SetSyscall, the call still opened a socket and answered its
  number, where the same done to 0x54 answered with the program's function. So the table
  isn't the whole of what Sony's answers, and another number taken that way would look
  empty here. None is known.
- The names are PS2SDK's, the community's, where it has one. Sony's aren't known.

## What makes a call done

1. Sony's 2.00 is watched in the emulator: what the call answers and changes, for
   ordinary arguments and at its edges.
2. A probe of its family asks it, and `probes/everycall.h` makes it once: Tabula's kernel
   is seen to fail.
3. Its function is written, with its row: what it can cause and its way in
   ([way-in.md](way-in.md)).
4. `promise` passes, by the routines and by their functions: the call loses nothing.
5. Its family's page says what was found, and its line here changes.

A console is asked afterwards, one call at a time and by agreement. A call whose effect
the emulator can't show is left out, and its line says why; so is one that Sony's own
kernel does nothing useful with, such as its alarms.

## The list

| Number | PS2SDK's name | Sony's 2.00 has | Tabula's |
|---|---|---|---|
| 0x00 | RFU000 | nothing | Nothing to write |
| 0x01 | ResetEE | Sony's | **Answered:** answers, the short way ([hardware](hardware.md)) |
| 0x02 | SetGsCrt | Sony's | **Answered:** answers, the long way ([display](display.md)) |
| 0x03 | (no name known) | nothing | Nothing to write |
| 0x04 | KExit | Sony's | **Answered:** leaves, the long way ([loadexec](loadexec.md)) |
| 0x05 | ResumeIntrDispatch | Sony's | Left out as a thread's call, which stops Sony's kernel; as -5 from a handler it's the way back, which Tabula has ([small](small.md)) |
| 0x06 | LoadExecPS2 | Sony's | **Answered:** leaves, the long way ([loadexec](loadexec.md)) |
| 0x07 | ExecPS2 | Sony's | **Answered:** leaves, the long way ([exec](exec.md)) |
| 0x08 | ResumeT3IntrDispatch | the library's, in a program of PS2SDK's | Not written: a program brings its own |
| 0x09 | RFU009 | Sony's | **Answered:** answers, the short way ([small](small.md)) |
| 0x0A | AddSbusIntcHandler | Sony's | **Answered:** answers, the long way ([interrupts](interrupts.md)) |
| 0x0B | RemoveSbusIntcHandler | Sony's | **Answered:** answers, the long way ([interrupts](interrupts.md)) |
| 0x0C | Interrupt2Iop | Sony's | **Answered:** answers, the short way ([small](small.md)) |
| 0x0D | SetVTLBRefillHandler | Sony's | **Answered:** answers, the long way ([vhandlers](vhandlers.md)) |
| 0x0E | SetVCommonHandler | Sony's | **Answered:** answers, the long way ([vhandlers](vhandlers.md)) |
| 0x0F | SetVInterruptHandler | Sony's | **Answered:** answers, the short way ([interrupts](interrupts.md)) |
| 0x10 | AddIntcHandler | Sony's | **Answered:** answers, the long way ([interrupts](interrupts.md)) |
| 0x11 | RemoveIntcHandler | Sony's | **Answered:** answers, the long way ([interrupts](interrupts.md)) |
| 0x12 | AddDmacHandler | Sony's | **Answered:** answers, the long way ([interrupts](interrupts.md)) |
| 0x13 | RemoveDmacHandler | Sony's | **Answered:** answers, the long way ([interrupts](interrupts.md)) |
| 0x14 | EnableIntc | Sony's, one function with 0x1A | **Answered:** answers, the shortest way ([interrupts](interrupts.md)) |
| 0x15 | DisableIntc | Sony's, one function with 0x1B | **Answered:** answers, the shortest way ([interrupts](interrupts.md)) |
| 0x16 | EnableDmac | Sony's, one function with 0x1C | **Answered:** answers, the shortest way ([interrupts](interrupts.md)) |
| 0x17 | DisableDmac | Sony's, one function with 0x1D | **Answered:** answers, the shortest way ([interrupts](interrupts.md)) |
| 0x18 | SetAlarm (Sony's own) | Sony's, one function with 0x1E | **Answered:** answers, the long way, with alarms that work where Sony's don't: Tabula's choice ([alarms](alarms.md)) |
| 0x19 | ReleaseAlarm (Sony's own) | Sony's, one function with 0x1F | **Answered:** answers, the long way, with alarms that work where Sony's don't: Tabula's choice ([alarms](alarms.md)) |
| 0x1A | iEnableIntc | Sony's, one function with 0x14 | **Answered:** answers, the shortest way ([interrupts](interrupts.md)) |
| 0x1B | iDisableIntc | Sony's, one function with 0x15 | **Answered:** answers, the shortest way ([interrupts](interrupts.md)) |
| 0x1C | iEnableDmac | Sony's, one function with 0x16 | **Answered:** answers, the shortest way ([interrupts](interrupts.md)) |
| 0x1D | iDisableDmac | Sony's, one function with 0x17 | **Answered:** answers, the shortest way ([interrupts](interrupts.md)) |
| 0x1E | iSetAlarm (Sony's own) | Sony's, one function with 0x18 | **Answered:** answers, the long way, with alarms that work where Sony's don't: Tabula's choice ([alarms](alarms.md)) |
| 0x1F | iReleaseAlarm (Sony's own) | Sony's, one function with 0x19 | **Answered:** answers, the long way, with alarms that work where Sony's don't: Tabula's choice ([alarms](alarms.md)) |
| 0x20 | CreateThread | Sony's | **Answered:** answers, the short way ([threads](threads.md)) |
| 0x21 | DeleteThread | Sony's | **Answered:** answers, the short way ([threads](threads.md)) |
| 0x22 | StartThread | Sony's | **Answered:** changes, the short way ([threads](threads.md)) |
| 0x23 | ExitThread | Sony's | **Answered:** leaves, the long way ([threads](threads.md)) |
| 0x24 | ExitDeleteThread | Sony's | **Answered:** leaves, the long way ([threads](threads.md)) |
| 0x25 | TerminateThread | Sony's | **Answered:** answers, the long way ([threads](threads.md)) |
| 0x26 | iTerminateThread | Sony's | **Answered:** answers, the long way ([threads](threads.md)) |
| 0x27 | DisableDispatchThread | Sony's | **Answered:** answers, the short way ([threads](threads.md)) |
| 0x28 | EnableDispatchThread | Sony's | **Answered:** answers, the short way ([threads](threads.md)) |
| 0x29 | ChangeThreadPriority | Sony's | **Answered:** changes, the short way ([threads](threads.md)) |
| 0x2A | iChangeThreadPriority | Sony's | **Answered:** changes, the short way ([threads](threads.md)) |
| 0x2B | RotateThreadReadyQueue | Sony's | **Answered:** changes, the short way ([threads](threads.md)) |
| 0x2C | iRotateThreadReadyQueue | Sony's | **Answered:** changes, the short way ([threads](threads.md)) |
| 0x2D | ReleaseWaitThread | Sony's | **Answered:** changes, the short way ([threads](threads.md)) |
| 0x2E | iReleaseWaitThread | Sony's | **Answered:** changes, the short way ([threads](threads.md)) |
| 0x2F | GetThreadId | Sony's | **Answered:** answers, the shortest way ([threads](threads.md)) |
| 0x30 | ReferThreadStatus | Sony's, one function with 0x31 | **Answered:** answers, the shortest way ([threads](threads.md)) |
| 0x31 | iReferThreadStatus | Sony's, one function with 0x30 | **Answered:** answers, the shortest way ([threads](threads.md)) |
| 0x32 | SleepThread | Sony's | **Answered:** changes, the short way ([threads](threads.md)) |
| 0x33 | WakeupThread | Sony's | **Answered:** changes, the short way ([threads](threads.md)) |
| 0x34 | iWakeupThread | Sony's | **Answered:** changes, the shortest way ([threads](threads.md)) |
| 0x35 | CancelWakeupThread | Sony's, one function with 0x36 | **Answered:** answers, the shortest way ([threads](threads.md)) |
| 0x36 | iCancelWakeupThread | Sony's, one function with 0x35 | **Answered:** answers, the shortest way ([threads](threads.md)) |
| 0x37 | SuspendThread | Sony's, one function with 0x38 | **Answered:** answers, the short way ([threads](threads.md)) |
| 0x38 | iSuspendThread | Sony's, one function with 0x37 | **Answered:** answers, the short way ([threads](threads.md)) |
| 0x39 | ResumeThread | Sony's | **Answered:** changes, the short way ([threads](threads.md)) |
| 0x3A | iResumeThread | Sony's | **Answered:** changes, the short way ([threads](threads.md)) |
| 0x3B | RFU059 | Sony's | **Answered:** answers, the short way ([small](small.md)) |
| 0x3C | RFU060 | Sony's | **Answered:** answers, the long way ([threads](threads.md)) |
| 0x3D | RFU061 | Sony's | **Answered:** answers, the long way ([threads](threads.md)) |
| 0x3E | EndOfHeap | Sony's | **Answered:** answers, the long way ([threads](threads.md)) |
| 0x3F | (no name known) | nothing | Nothing to write |
| 0x40 | CreateSema | Sony's | **Answered:** answers, the short way ([semaphores](semaphores.md)) |
| 0x41 | DeleteSema | Sony's | **Answered:** changes, the short way ([semaphores](semaphores.md)) |
| 0x42 | SignalSema | Sony's | **Answered:** changes, the short way ([semaphores](semaphores.md)) |
| 0x43 | iSignalSema | Sony's | **Answered:** changes, the shortest way ([semaphores](semaphores.md)) |
| 0x44 | WaitSema | Sony's | **Answered:** changes, the short way ([semaphores](semaphores.md)) |
| 0x45 | PollSema | Sony's, one function with 0x46 | **Answered:** answers, the short way ([semaphores](semaphores.md)) |
| 0x46 | iPollSema | Sony's, one function with 0x45 | **Answered:** answers, the shortest way ([semaphores](semaphores.md)) |
| 0x47 | ReferSemaStatus | Sony's, one function with 0x48 | **Answered:** answers, the shortest way ([semaphores](semaphores.md)) |
| 0x48 | iReferSemaStatus | Sony's, one function with 0x47 | **Answered:** answers, the shortest way ([semaphores](semaphores.md)) |
| 0x49 | iDeleteSema | Sony's | **Answered:** changes, the short way ([small](small.md)) |
| 0x4A | SetOsdConfigParam | Sony's | **Answered:** answers, the long way ([start](start.md)) |
| 0x4B | GetOsdConfigParam | Sony's | **Answered:** answers, the long way ([start](start.md)) |
| 0x4C | GetGsHParam | Sony's | **Answered:** answers, the short way ([small](small.md)) |
| 0x4D | GetGsVParam | Sony's | **Answered:** answers, the long way ([display](display.md)) |
| 0x4E | SetGsHParam | Sony's | **Answered:** answers, the short way ([small](small.md)) |
| 0x4F | SetGsVParam | Sony's | **Answered:** answers, the long way ([display](display.md)) |
| 0x50 | CreateEventFlag (under 2.00: how many threads) | Sony's | **Answered:** answers, the short way ([small](small.md)) |
| 0x51 | DeleteEventFlag (under 2.00: how many semaphores) | Sony's | **Answered:** answers, the short way ([small](small.md)) |
| 0x52 | SetEventFlag (under 2.00: how many of the kernel's own alarms) | Sony's | **Answered:** answers, the short way ([small](small.md)) |
| 0x53 | iSetEventFlag (under 2.00: how many handlers) | Sony's | **Answered:** answers, the short way ([small](small.md)) |
| 0x54 | xlaunch | nothing | Nothing to write |
| 0x55 | PutTLBEntry | the library's, in a program of PS2SDK's | Not written: a program brings its own |
| 0x56 | SetTLBEntry | the library's, in a program of PS2SDK's | Not written: a program brings its own |
| 0x57 | GetTLBEntry | the library's, in a program of PS2SDK's | Not written: a program brings its own |
| 0x58 | ProbeTLBEntry | the library's, in a program of PS2SDK's | Not written: a program brings its own |
| 0x59 | ExpandScratchPad | the library's, in a program of PS2SDK's | Not written: a program brings its own |
| 0x5A | Copy | the program's library's | Not written: a program brings its own |
| 0x5B | GetEntryAddress | the library's, in a program of PS2SDK's | Not written: a program brings its own |
| 0x5C | EnableIntcHandler | Sony's | **Answered:** answers, the short way ([interrupts](interrupts.md)) |
| 0x5D | DisableIntcHandler | Sony's | **Answered:** answers, the short way ([interrupts](interrupts.md)) |
| 0x5E | EnableDmacHandler | Sony's | **Answered:** answers, the short way ([interrupts](interrupts.md)) |
| 0x5F | DisableDmacHandler | Sony's | **Answered:** answers, the short way ([interrupts](interrupts.md)) |
| 0x60 | KSeg0 | Sony's | Left out: Config read 0 after it, which a console would have to confirm ([small](small.md)) |
| 0x61 | EnableCache | Sony's | **Answered:** answers, the long way ([small](small.md)) |
| 0x62 | DisableCache | Sony's | **Answered:** answers, the long way ([small](small.md)) |
| 0x63 | GetCop0 | Sony's, one function with 0x67 | **Answered:** answers, the long way ([small](small.md)) |
| 0x64 | FlushCache | Sony's, one function with 0x68 | **Answered:** answers, the short way ([start](start.md)) |
| 0x65 | (no name known) | Sony's, one function with 0x69 | **Answered:** answers, the short way ([small](small.md)) |
| 0x66 | CpuConfig | Sony's, one function with 0x6A | **Answered:** answers, the short way ([small](small.md)) |
| 0x67 | iGetCop0 | Sony's, one function with 0x63 | **Answered:** answers, the long way ([small](small.md)) |
| 0x68 | iFlushCache | Sony's, one function with 0x64 | **Answered:** answers, the short way ([small](small.md)) |
| 0x69 | RFU105 | Sony's, one function with 0x65 | **Answered:** answers, the short way ([small](small.md)) |
| 0x6A | iCpuConfig | Sony's, one function with 0x66 | **Answered:** answers, the short way ([small](small.md)) |
| 0x6B | SifStopDma | Sony's | **Answered:** answers, the short way ([sif](sif.md)) |
| 0x6C | SetCPUTimerHandler | Sony's | **Answered:** answers, the short way ([interrupts](interrupts.md)) |
| 0x6D | SetCPUTimer | Sony's | **Answered:** answers, the short way ([interrupts](interrupts.md)) |
| 0x6E | SetOsdConfigParam2 | Sony's | **Answered:** answers, the long way ([start](start.md)) |
| 0x6F | GetOsdConfigParam2 | Sony's | **Answered:** answers, the long way ([start](start.md)) |
| 0x70 | GsGetIMR | Sony's | **Answered:** answers, the shortest way ([start](start.md)) |
| 0x71 | GsPutIMR | Sony's | **Answered:** answers, the shortest way ([start](start.md)) |
| 0x72 | SetPgifHandler | Sony's | **Answered:** answers, the short way ([interrupts](interrupts.md)) |
| 0x73 | SetVSyncFlag | Sony's | **Answered:** answers, the long way ([interrupts](interrupts.md)) |
| 0x74 | SetSyscall | Sony's | **Answered:** answers, the long way ([setsyscall](setsyscall.md)) |
| 0x75 | print | Sony's | **Answered:** answers, the long way ([small](small.md)) |
| 0x76 | sceSifDmaStat | Sony's | **Answered:** answers, the shortest way ([sif](sif.md)) |
| 0x77 | sceSifSetDma | Sony's | **Answered:** answers, the short way ([sif](sif.md)) |
| 0x78 | sceSifSetDChain | Sony's | **Answered:** answers, the short way ([sif](sif.md)) |
| 0x79 | sceSifSetReg | Sony's | **Answered:** answers, the short way ([sif](sif.md)) |
| 0x7A | sceSifGetReg | Sony's | **Answered:** answers, the short way ([sif](sif.md)) |
| 0x7B | ExecOSD | Sony's | **Answered:** leaves, the long way ([loadexec](loadexec.md)) |
| 0x7C | Deci2Call | Sony's, taken before the table | **Answered:** answers, the long way ([deci2](deci2.md)) |
| 0x7D | PSMode | Sony's | **Answered:** answers, the long way ([small](small.md)) |
| 0x7E | MachineType | Sony's | **Answered:** answers, the short way ([small](small.md)) |
| 0x7F | GetMemorySize | Sony's | **Answered:** answers, the shortest way ([start](start.md)) |
| 0x80 | GetGsDxDyOffset | Sony's | **Answered:** answers, the short way ([small](small.md)) |
| 0x81 | (no name known) | nothing | Nothing to write |
| 0x82 | InitTLB | Sony's | **Answered:** answers, the short way ([hardware](hardware.md)) |
| 0x83 | FindAddress | nothing | Nothing to write |
| 0x84 | (no name known) | nothing | Nothing to write |
| 0x85 | SetMemoryMode | nothing | Nothing to write |
| 0x86 | GetMemoryMode | nothing | Nothing to write |
| 0x87 | ExecPSX | nothing | Nothing to write |
| 0xFC | SetAlarm, as libraries make it | the library's, in a program of PS2SDK's, one function with 0xFD | **Answered:** answers, the long way ([alarms](alarms.md)) |
| 0xFD | iSetAlarm by PS2SDK's numbers, ReleaseAlarm by a game's | the library's, in a program of PS2SDK's, one function with 0xFC | **Answered:** answers, the long way ([alarms](alarms.md)) |
| 0xFE | ReleaseAlarm by PS2SDK's numbers | the library's, in a program of PS2SDK's, one function with 0xFF | **Answered:** answers, the long way ([alarms](alarms.md)) |
| 0xFF | iReleaseAlarm | the library's, in a program of PS2SDK's, one function with 0xFE | **Answered:** answers, the long way ([alarms](alarms.md)) |

The reboot's own call isn't in the list: it's a number of Tabula's, for the hand-over
([reboot.md](reboot.md)).

## Open

- A console's word on any of the calls that were only watched: asked one at a time.
- None of the census's ten games makes any of the calls taken on 2026-12-30, nor KSeg0:
  the list is wider than those games ask, and which of it a game outside them uses isn't
  known.
- What Sony's own kernel has behind the eight numbers a library replaces.
- SetSyscall of 0x7C: Sony's goes on answering Deci2Call itself, and Tabula's would call
  the program's function. No program is known to do it.
- Whether any number but 0x7C is taken before the table.
- Whether BIOS 1.10's list is this one: it wasn't looked at.
