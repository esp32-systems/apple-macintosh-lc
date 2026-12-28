# Where it is

28th December 2026. The machine is written, and System 7.5 starts from its hard disk to the Finder, with the keyboard and mouse. That is in a small program for tests on the PC (`build/harness`, not committed). There is no application yet, and nothing has been on the board.

| Part | Where |
| --- | --- |
| The V8 : memory, interrupts, palette, picture, time | `source/components/maclc/src/maclc.c` |
| Sound, serial ports, floppy controller (only enough to be found) | `asc.c`, `scc.c`, `swim.c` there |
| The Egret, and the ADB keyboard and mouse | `source/components/egret` |
| SCSI, disk images, and our own disk driver | `source/components/disk` |
| The processor, from the Amiga | `source/components/cpu68020` |

ROMs are in `build/roms/maclc` (and `egret`, for MAME), and System 7.5 in `disks/system75`. Neither is committed. Use a copy of the disk, as the Mac writes to it. That one says it wasn't shut down properly the first time, as it was like that when it came.

## Found on the way

- The ROM looks for a coprocessor with `MOVES` in function code 7. That has to be a bus error, or System 7.5 stops with "floating point coprocessor not installed".
- AppleTalk only sends when the serial chip's hunt bit is on (register 0, bit 4). Without it, starting stops early in the progress bar.
- `System7.5.dsk` is a volume by itself, with no partitions and no driver. `disk.c` puts 96 blocks before it, with both. Its driver is `disk/driver/driver.s`.
- clang's 68000 assembler never finishes if it is given a branch to choose the size of, or padding of an odd number of bytes.

## Next

The application (phase 2, and 7) : rename what came from the Amiga, `source/maclc`, the menu, `control.py` and the debugger.
