# Plans

An emulator of the Macintosh LC (1990) for the Olimex ESP32-P4-PC board and the PC. Tick each box the moment it is done.

It starts from the Amiga 1200's emulator, which has the same processor (a 68020 with a 16 bit bus, at 14MHz instead of 16) and keeps its full speed on the board.

## 1. Plans

- [x] This file, `hardware.md`, `aistatus.md`, the local repository

## 2. The framework

- [x] Copied from amiga-1200 and renamed, without the Amiga's chips
- [ ] `testdisplay` runs on the PC, and builds for the board

**Done when** both work, and no Amiga name is left where it shouldn't be.

## 3. The processor

- [x] The 68020 in the LC's memory map : RAM, ROM, and the overlay at reset
- [x] Its own tests still pass
- [ ] Its speed on the board, in that map

**Done when** the board's speed is measured. The Mac's Finder doesn't stop the processor when it is idle, as Workbench does, so it is busy all the time. The owner is told what share of core 0 it takes.

## 4. The ROM starts (needs the ROM)

- [x] VIA 1, and the V8's second one ("pseudo VIA") ; interrupts at levels 1, 2 and 4
- [x] The Egret's work : ADB, the clock, the settings memory (PRAM), reset. Done by us, not by running its own program
- [x] The SCC enough to be found
- [x] `control.py`
- [x] The debugger

**Done when** the ROM has done its tests, and shows the disk with a question mark.

## 5. Picture, keyboard and mouse

- [x] 1, 2, 4 and 8 bits a pixel, 512 x 384 and 640 x 480 ; 16 bits at 512 x 384
- [x] The Ariel's palette
- [x] ADB keyboard and mouse

**Done when** the pointer moves.

## 6. Disks (needs system disks)

- [x] SCSI : a hard disk image, through the 5380
- [x] Floppies : 400K, 720K, 800K and 1.44M images, read, written and formatted
- [ ] One that is from a real Mac, and one that it starts from
- [ ] A folder on the SD card as a disk, if it can be done

**Done when** System 7 shows the Finder from a hard disk, and a program runs.

## 7. The menu and settings

- [x] Memory (2, 4, 6, 10M), the monitor, the disks

## 8. Sound

- [x] The V8's sound chip : 8 bits, one channel, 22254.5Hz
- [ ] Somebody has listened to it (it has only been measured)

## 9. Turbo

- [x] 1 to 8 times, and less when there isn't time for it
- [ ] What the board has time for

## 10. Real programs, compared with MAME's `maclc`

- [x] Five games, played a little by script
- [x] 16 bit colour, and the chime, compared with MAME's

## 11. The rest of the documents, and the release

- [x] The documents, the licence, and `build.yml`
- [x] Tests that need no ROM, and one for the whole Mac
- [ ] Tried on the board, and passed by the owner
- [ ] On GitHub, built there, and released
