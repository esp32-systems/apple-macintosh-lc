# Where it is

28th December 2026. The PC version starts System 7.5 from its hard disk to the Finder, with the keyboard, mouse, clock, menu and `control.py`. The board's file compiles (1.5MB) and has never been on a board.

    build/maclc -storage build/carda -disk0 /software/apple-macintosh-lc/System7.5.dsk

The system's name is `apple-macintosh-lc` : its directories on the card are `/software/apple-macintosh-lc` (settings, `pram.bin`, disks) and `/software/apple-macintosh-lc/system` (the ROM), and that is what the board's program says it is (`PROJECT` in `source/maclc/Makefile`). The PC's program and the source's directories are still `maclc`.

| Part | Where |
| --- | --- |
| The application : menu, settings, input | `source/maclc` |
| Its picture on the display, and its clock | `video.c` and `run.c` in `source/components/maclc/src` |
| The V8 : memory, interrupts, palette, picture, time | `source/components/maclc/src/maclc.c` |
| Sound, serial ports, floppy controller (a SWIM) | `asc.c`, `scc.c`, `swim.c` there |
| The Egret, and the ADB keyboard and mouse | `source/components/egret` |
| SCSI, disk images, our own disk driver, and the floppy drive | `source/components/disk` |
| The processor, from the Amiga | `source/components/cpu68020` |

ROMs are in `build/roms/apple-macintosh-lc` (and `egret`, for MAME), and System 7.5 in `disks/system75`. Neither is committed. Use a copy of the disk, as the Mac writes to it. That one says it wasn't shut down properly the first time, as it was like that when it came.

## Found on the way

- The ROM looks for a coprocessor with `MOVES` in function code 7. That has to be a bus error, or System 7.5 stops with "floating point coprocessor not installed".
- AppleTalk only sends when the serial chip's hunt bit is on (register 0, bit 4). Without it, starting stops early in the progress bar.
- `System7.5.dsk` is a volume by itself, with no partitions and no driver. `disk.c` puts 96 blocks before it, with both. Its driver is `disk/driver/driver.s`.
- The Egret has to look for the mouse and keyboard every frame. It was once a second, which lost quick clicks and made the pointer jump.
- After formatting a track of an 800K disk, the ROM wants sector 0 to come next, or it says that it failed.
- clang's 68000 assembler never finishes if it is given a branch to choose the size of, or padding of an odd number of bytes.

## Seen working on the PC

The chime, menus and submenus, 256 colours (Monitors), the Calculator, Jigsaw Puzzle, and the disk's window. The games on the disk were played by script :

| | |
| --- | --- |
| Dark Castle | Two rooms : walks, throws, jumps, dies and starts again. In the Great Hall the doors are chosen with 1 to 4 |
| Maelstrom | Turned, flew and shot : 1,500 points. Its keys are Shift, Control, Space, Command and Option. Black for about 15 seconds while it loads |
| Rescue! | A whole game, lost |
| Falcon | Took off (W lets the brakes go, = is the throttle) and climbed to 1,800 feet |
| Oregon Trail | Shopped, chose May, and got to Independence |

The sound was measured in `-wav` recordings, not heard. The chime's pitches are within 0.05% of those in MAME's recording. Long sounds had gaps of 10 to 45ms when the disk was used, as our driver did all of a transfer at once, with the interrupts waiting. It now does 16K at a time, and they have gone.

512 x 384 has thousands of colours, 16 bits a pixel (Monitors, with `-monitor 512`). The same words put in the video memory gave the same picture as MAME's, in every pixel (`build/mame/hi16.lua`).

Floppies : blank images were formatted by the Mac as 800K, 1.44M and DOS 720K, on the 800K also at 8 times the processor's speed. Files copied to an 800K and a 1.44M one, put away, were compared with those on the hard disk : the same, except one byte in the part of a resource file that the Finder writes in. 400K, 720K, 800K and DiskCopy 4.2 images were read, and SimpleText ran from an 800K and a 400K one. No image that was made by a real Mac has been tried, as there were none, and nothing has been started from a floppy.

The debugger's screen and each of its keys (it is the Amiga's).

The processor's own tests (`source/components/cpu68020/test`) : no failures, in 3.3 million of the 68020's instructions and 770,000 of the 68000's, against Musashi.

Turbo is up to 8 times. When frames are late it is less, so the clock and the sound are still right : asked for 8 at 16 times real speed, the PC ran at 16.00 with a turbo of 3 to 6. On the PC the Finder and the games are about 38 times real speed. Nearly all of that is the processor's instructions (`gprof`), and no chip or picture is worth changing. The processor's core is the Amiga's, with its handlers in internal RAM.

The Windows version builds, and under Wine it draws the same picture as the Linux one.

How to test it all is in `tests.md`, and what was tried is in `../validation.md`.

## Next

On the board, with the owner : does it start, its speed (`control.py cores`), and what turbo there is time for. Somebody has to listen to it. Then a floppy from a real Mac, and the release (`github.md`) : the repository isn't on GitHub yet, and `build.yml` has never been run there.
