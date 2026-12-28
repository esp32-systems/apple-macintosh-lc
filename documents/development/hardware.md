# The Macintosh LC

What is known before starting. **The addresses are from memory, and are to be checked against the ROM and MAME's `maclc` as each part is written.**

| | |
| --- | --- |
| Processor | 68020 at 15.6672MHz, on a 16 bit bus. No MMU, and no 68881 unless one is in its slot |
| Memory | 2M on the board, up to 10M |
| ROM | 512K |
| V8 | One chip : memory, video, sound, the second VIA |
| Video | 512 x 384 (12" RGB) or 640 x 480 (VGA). 256K of video memory, or 512K |
| Palette | Ariel, 256 colours of 16 million |
| Sound | Apple Sound Chip, the V8's kind : one channel, 8 bits, 22257Hz, with a FIFO |
| Egret | A 68HC05 : ADB (keyboard and mouse), the clock, PRAM, power and reset. It talks through VIA 1's shift register |
| SCSI | 5380, with help to move blocks |
| Floppy | SWIM : 800K GCR, 1.44M MFM |
| Serial | SCC (85C30), 2 ports |

## Memory map (24 bits)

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
