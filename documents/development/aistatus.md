# Where it is

28th December 2026. The PC version starts System 7.5 from its hard disk to the Finder, with the keyboard, mouse, clock, menu and `control.py`. The board's file compiles (1.5MB) and has never been on a board.

    build/maclc -storage build/carda -disk0 /apple-macintosh-lc/System7.5.dsk

The system's name is `apple-macintosh-lc` : its directories on the card are `/apple-macintosh-lc` (settings, `pram.bin`, disks) and `/roms/apple-macintosh-lc`, and that is what the board's program says it is (`PROJECT` in `source/maclc/Makefile`). The PC's program and the source's directories are still `maclc`.

| Part | Where |
| --- | --- |
| The application : menu, settings, input | `source/maclc` |
| Its picture on the display, and its clock | `video.c` and `run.c` in `source/components/maclc/src` |
| The V8 : memory, interrupts, palette, picture, time | `source/components/maclc/src/maclc.c` |
| Sound, serial ports, floppy controller (only enough to be found) | `asc.c`, `scc.c`, `swim.c` there |
| The Egret, and the ADB keyboard and mouse | `source/components/egret` |
| SCSI, disk images, and our own disk driver | `source/components/disk` |
| The processor, from the Amiga | `source/components/cpu68020` |

ROMs are in `build/roms/apple-macintosh-lc` (and `egret`, for MAME), and System 7.5 in `disks/system75`. Neither is committed. Use a copy of the disk, as the Mac writes to it. That one says it wasn't shut down properly the first time, as it was like that when it came.

## Found on the way

- The ROM looks for a coprocessor with `MOVES` in function code 7. That has to be a bus error, or System 7.5 stops with "floating point coprocessor not installed".
- AppleTalk only sends when the serial chip's hunt bit is on (register 0, bit 4). Without it, starting stops early in the progress bar.
- `System7.5.dsk` is a volume by itself, with no partitions and no driver. `disk.c` puts 96 blocks before it, with both. Its driver is `disk/driver/driver.s`.
- The Egret has to look for the mouse and keyboard every frame. It was once a second, which lost quick clicks and made the pointer jump.
- clang's 68000 assembler never finishes if it is given a branch to choose the size of, or padding of an odd number of bytes.

## Seen working on the PC

The chime, menus and submenus, 256 colours (Monitors), the Calculator, Jigsaw Puzzle, and the disk's window. Dark Castle (its title), Rescue! (its game's screen) and Maelstrom (its first notice, in greys and in 256 colours) start and make sound ; none has been played, and the sound was measured, not listened to. Maelstrom's screen is black for about 15 seconds while it loads. For tests, `-do` can put the pointer anywhere (`at<x>/<y>`). The Finder is ready at about frame 8200, after Return at 3000.

## Next

Playing the games, and hearing them ; Falcon and Oregon Trail ; 512 x 384 in 16 bit colour, the debugger, floppies, then its speed on the board.
