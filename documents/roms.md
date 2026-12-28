# The ROM, and system disks

The Mac needs its ROM, and a disk with a system on it. Neither is in the repository, or built in.

## The ROM

**It goes in `/systems/roms/apple-macintosh-lc/` on the SD card**, with the name `350eacf0.rom`. On a PC the "SD card" is the `-storage` directory. If it isn't there, `build/roms/apple-macintosh-lc/`, beside the program, is looked in.

| File | Bytes | What it is | SHA-256 |
| --- | --- | --- | --- |
| `350eacf0.rom` | 524288 | A Macintosh LC's. `350EACF0` is its sum, in its first four bytes | `129391cc72f84c2b321709cad8281e30a45e50b3cf6e7afe7434c4d32c7b9d5b` |

Its SHA-1 is `6bef5853ae736f3f06c2b4e79772f65910c3b7d4`. The sums are of the owner's file. It is the one that MAME's `maclc` starts with.

If it is missing, or is the wrong size, the display says so. The Mac starts by itself when it is there, so it can be sent to a board that is waiting : `python3 source/scripts/control.py roms`.

Only its size is checked. An LC II's, or another Mac's, hasn't been tried, and isn't likely to work.

### Getting it

**Nobody gives it away with leave to.** It is Apple's, and Apple has never sold it by itself. If you have a Macintosh LC you can read its ROM, with a program on the Mac that saves it as a file.

If you have it in a directory, whatever it is called there, this looks at what is in each file, and copies the right one to `build/roms/apple-macintosh-lc` :

```
python3 source/scripts/getroms.py /path/to/its/directory
```

## The Egret's

A real one has a small second processor, the Egret, with a program of its own (`341s0850.bin`, 4352 bytes, and others). **It isn't needed** : the emulator does its work itself. MAME wants it, to compare the two.

## System disks

An LC needs System 6.0.6 or later, and it runs up to 7.5.5. It was made with 7.5, on an image of a hard disk, and nothing else has been tried. They are Apple's too, and nowhere is known to give them away with leave to, so there is no link here.

An image that another emulator made will usually do : see "Hard disks" in [usage.md](usage.md).

## May they be published?

No. The ROM and the systems are Apple's. Most programs and games are still somebody's too, even if they can't be bought.

## Checking

```
sha256sum 350eacf0.rom
```
