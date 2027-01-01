# Using it

It is a Macintosh LC with a hard disk. What it needs, and where that goes, is in [roms.md](roms.md).

## On a PC

```
make -C source/maclc emulator
build/maclc -storage mycard -disk0 /software/apple-macintosh-lc/System7.5.dsk
```

It needs a C compiler, CMake and SDL3. `mycard` is a directory that stands for the board's SD card, so the disk here is `mycard/apple-macintosh-lc/System7.5.dsk`. Without `-storage` it is the current directory. A disk that is chosen in the menu instead is there again the next time.

| | |
| --- | --- |
| `<file>` | Start this file, from anywhere on the PC. It can be before or after the options |
| `-start <file>` | Start one that is on the storage |
| `-disk0 <file>` to `-disk6 <file>` | A hard disk's image |
| `-floppy <file>` | A floppy disk's image |
| `-ram <n>` | Megabytes : 2, 4, 6 or 10 |
| `-monitor <n>` | 640 for 640 x 480, 512 for 512 x 384 |
| `-turbo <n>` | The processor's speed only, up to 8 times |
| `-speed <n>` | All of its speed, 1 to 16 times. 0 is flat out |
| `-rom <file>` | The ROM, from anywhere on the PC |
| `-headless` `-control [port]` `-debug` | No window, `control.py`, and start in the debugger |

`build/maclc --help` lists the rest, which are for tests.

## Starting it

After its chime the Mac looks for a disk with a system on it. A picture of a disk with a question mark means that it hasn't found one : choose "Hard disk 0" in the menu, then "Off and on again".

**Choose Shut Down in the Special menu before you turn it off**, as on a real one. If you don't, it says so the next time, and some of what it was writing may be lost.

## The keys

| | |
| --- | --- |
| Command | The Windows key, or the menu key |
| Option | Alt |
| Everything else | As it is on the keyboard. Delete on a Mac is Backspace |

Any of the mouse's buttons is the Mac's one.

| The emulator's own | |
| --- | --- |
| Ctrl-F11 | The menu |
| Scroll Lock | The debugger |
| Ctrl-Escape | Restart |
| Ctrl-F12 | Turbo : 4 times, or normal again |

## The menu

Arrow keys move and change, Return chooses, and Delete takes a disk out. The Mac is stopped while the menu is open. The settings are kept in `/software/apple-macintosh-lc/maclc.cfg`, and what the Mac keeps for itself is in `pram.bin` beside it.

- **Floppy** : see below.
- **Hard disk 0 to 3** : the Mac only looks for these when it starts, so choose "Off and on again" after a change.
- **Memory** and **Monitor** : these too are from when it is next turned on.
- **Processor** : "4 times as quick" makes the Mac's programs run faster, but its clock, sound and picture are as before. If there isn't time for that much, it is less.
- **Speed** : all of it, flat out.
- **Volume**.

The number of colours is chosen on the Mac, in the Monitors control panel : up to 256, or thousands on the 512 x 384 monitor.

## Hard disks

An image can be of a whole disk, or of a volume by itself (often `.dsk`), which many files for other emulators are. The emulator gives one of those what a disk has before it. The names listed are `.dsk`, `.img`, `.hda`, `.hdv` and `.image`.

**The Mac writes on them.** Keep a copy of one that matters. If the file is read only, so is the disk.

## Floppy disks

Choose "Floppy" in the menu, and the Mac sees the disk at once. An image is only the sectors, and its size says what it is :

| Bytes | |
| --- | --- |
| 409600 | 400K, one side |
| 819200 | 800K |
| 737280 | 720K, a PC's |
| 1474560 | 1.44M |

DiskCopy 4.2 files (`.image`, `.dc42`) are used too, but can't be written.

**To take one out, put it away on the Mac** : drag it to the Trash, or press Command-Y. Delete in the menu pulls it out by force, when the Mac may still have something to write.

**To make a new one**, make a file of the right size, put it in, and the Mac offers to initialize it. On Linux :

```
truncate -s 1474560 new.img
```

The floppy isn't remembered : the drive is empty each time the emulator starts.

## The debugger

Scroll Lock stops it, and shows the instructions, registers and memory. Its keys are the same in all of these emulators.

| | |
| --- | --- |
| Scroll Lock | Stop, and go on |
| F5 or Escape | Go on |
| F7, F8 | One instruction, or over a `jsr` |
| F9 | A breakpoint at the address at the top, or none |
| F1 | Turn it off and on |
| F2 | Back to the PC |
| 0 to 9, A to F | Type the address of the instructions. With Shift, of the memory |
| Up, Down | The memory shown, a screenful back or on |
| Tab | Hold it to see the Mac |

## Controlling it from the PC

`source/scripts/control.py` controls the emulator from a PC while it runs : the board, over its USB-C cable, or with `-r` the PC version, if that was started with `-control`. In the Windows and Linux downloads it is beside the emulator, as `control.py`, and needs Python 3. It copies files, changes disks, types, takes pictures, reads and changes memory, and measures the speed. [control.md](control.md) has all its commands, as `-h` does.

## The launcher

On a board with the launcher, which keeps several systems in its flash, **Shift-Pause goes to the launcher's menu**, and so does Ctrl-Alt-AltGr with Shift. The Mac is stopped at once, as when the board is reset, so shut it down first. Without the launcher it does nothing.
