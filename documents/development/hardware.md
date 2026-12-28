# The Macintosh LC

The memory map was checked against MAME's `maclc` on 28th December 2026. `build/mame/tap.lua` records what the ROM says to the VIA there.

| | |
| --- | --- |
| Processor | 68020 at 15.6672MHz, on a 16 bit bus. No MMU, and no 68881 unless one is in its slot |
| Memory | 2M on the board, up to 10M |
| ROM | 512K |
| V8 | One chip : memory, video, sound, the second VIA |
| Video | 512 x 384 (12" RGB) or 640 x 480 (VGA). 256K of video memory, or 512K |
| Palette | Ariel, 256 colours of 16 million |
| Sound | Apple Sound Chip, the V8's kind : one channel, 8 bits, 22254.5Hz (704 cycles of the processor a sample ; often given as 22257), with a FIFO |
| Egret | A 68HC05 : ADB (keyboard and mouse), the clock, PRAM, power and reset. It talks through VIA 1's shift register |
| SCSI | 5380, with help to move blocks |
| Floppy | SWIM : 800K GCR, 1.44M MFM |
| Serial | SCC (85C30), 2 ports |

## Memory map

Only address bit 31 and the low 24 are looked at. With bit 31 set there is nothing but the slot, so it is a bus error.

| Address | |
| --- | --- |
| `000000` | RAM, to `9FFFFF` at most. At reset the ROM is here until it is first used in its own place |
| `A00000` | ROM |
| `E00000` | The slot |
| `F00000` | VIA 1 |
| `F04000` | SCC |
| `F06000`, `F12000` | SCSI, moving blocks |
| `F10000` | SCSI |
| `F14000` | Sound |
| `F16000` | SWIM |
| `F24000` | Ariel |
| `F26000` | The second VIA |
| `F40000` | Video memory |

## Interrupts

1 is VIA 1 (the 60.15Hz tick, once a second, the Egret), 2 is the second VIA (the picture's end, sound, SCSI, the slot), 4 is the SCC.

## ROMs

| File | Size | SHA-1 |
| --- | --- | --- |
| `350eacf0.rom` | 524288 | `6bef5853ae736f3f06c2b4e79772f65910c3b7d4` |

MAME also wants the Egret's (`341s0850.bin`). This doesn't, as the Egret's work is done by our own code, but it is needed to compare with MAME.

The Egret's ROM isn't used by the emulator. The Macintosh starts when the Egret lets go of its reset.

## RAM

The first 2M (on the board) is always at `800000`. The second VIA's configuration register says what is at 0 : bits 6 and 7 are the size of the SIMMs (none, 2, 4, 8M), which come first, and the 2M on the board follows them, unless they are 8M. The first use of `A00000` ends the ROM's being at 0.

## The Egret

It is joined to VIA 1's shift register, and three bits of port B : 5 is the Mac's "session" (1 : one is going on), 4 is the Mac's "byte" signal, and 3 is the Egret's (0 : it has something to say). The Egret gives the clock, about 1,000 cycles a byte.

**Sending** : the shift register is put to output (ACR `1C`), bit 5 is set, and for each byte, SR is written, bit 4 set, the shift's interrupt waited for, SR read, and bit 4 cleared. At the end the shift register is put to input and bit 5 is cleared.

**The answer** : the Egret clears bit 3 and shifts in one byte, which is thrown away. The Mac sets bit 5, and for each byte waits for the interrupt, sets bit 4, reads SR, and clears bit 4. Bit 3 is set while the last byte is sent. The Mac then clears bit 5.

A packet is its kind (0 ADB, 1 the Egret's own, 2 an error, 3 a tick), and then what it has. The first that the ROM sends is `01 01 00`, and the answer is `01 00 01` : its kind, no error, and which command it was.

## The disk image

The owner's System 7.5 (224M) is a bare HFS volume. A SCSI disk has a partition map and a driver before that, so the emulator has to give those.
