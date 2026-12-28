# Sources

| Source | |
| --- | --- |
| The owner's ROM, disassembled as it ran | What it wants of the Egret, the floppy controller, and a disk it has formatted |
| MAME 0.289's source : `maclc`, `v8`, `egret`, `asc`, `swim`, `iwm`, `floppy` and its Macintosh drive | The memory map, registers, and how disks are laid out. **It was read for facts, and none of its code is here** |
| MAME, running | Pictures and sound to compare with |
| What is generally known of the Macintosh, which Claude knew | HFS, drivers, DiskCopy 4.2, ADB's codes |
| Musashi | To test the processor against. It is downloaded by its test, and isn't here |

## Code from the owner's other projects

| | |
| --- | --- |
| `amiga-1200` | Everything that isn't below : the 68020, and the framework |
| `commodore-128` | The menu, and the 6522 |

`maclc`, `egret` and `disk` are new.

## Code by others

| | |
| --- | --- |
| `display/src/lt8912b.c`, `esp_lcd_lt8912b.h` | Espressif's HDMI bridge driver, Apache 2.0 |
| `common/src/font.c` | From the Neo6502 firmware, MIT |
| `storage/src/usbkey.c` | By Veselin Sladkov and the owner. It has no licence notice |
| TinyUSB, ESP-IDF, esp_codec_dev | Downloaded when building |

**The licence is MIT** (`LICENSE`), with the parts by others in `NOTICE`.
