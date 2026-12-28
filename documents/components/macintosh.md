# The machine

## `maclc`

| | |
| --- | --- |
| `maclc.c` | The V8 : the memory map, both VIAs' interrupts, the palette, and time. A frame is 260,469 of the processor's cycles, 60.15 a second |
| `run.c` | Frames at the right speed, turbo, and what is counted |
| `video.c` | The picture on the display. It compares the video memory with what was last drawn, and only draws lines that differ. On the board core 1 does it |
| `asc.c` | The sound chip : a FIFO, read once in 704 cycles. The sound task keeps about 40ms in hand, and changes its rate by up to 1 in 256 to stay there |
| `swim.c` | The floppy controller : two chips in one, and how one becomes the other |
| `scc.c` | The serial ports, with nothing on them |

The processor runs until the next time that something will happen, which each chip is asked for (`MACLook`). An access to a chip that changes this ends the run early.

## `disk`

| | |
| --- | --- |
| `scsi.c` | The 5380, and a disk's commands |
| `disk.c` | Hard disk images. It gives a volume by itself a partition map and a driver |
| `driver/driver.s` | That driver, for the Mac. It asks the emulator to do each transfer, 16K at a time, by writing to `F28000`, where a real one has nothing |
| `floppy.c` | The floppy drive |

**A floppy's track is made when the head gets there**, as the bytes that would be on it, from the image's sectors. The Mac's own ROM reads those, and finds the sectors in them. What it writes is looked through for sectors as it comes, which go in the image. The disk turns as it is read, so no byte is ever late or missed. When a track has been formatted the head is put back to its start, as the ROM checks that sector 0 comes next.

If the Mac writes the PC's way on an Apple disk, or the other way about, it is formatting it, and the image becomes the other size.

## `egret`

The Egret's work, not its program : the clock, the 256 bytes of settings memory, and ADB, with a keyboard and a mouse. `../development/hardware.md` has how it talks.

## `via`

A 6522. The V8's second one isn't, and is in `maclc.c`.

## `cpu68020`

The Amiga 1200's, with bus errors added : a coprocessor that isn't there, and addresses with bit 31 set, are how the Mac finds out what it has. `test` tries it against Musashi, and `debugger` is its debugger.
