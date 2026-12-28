# What it doesn't do

## What it hasn't got

- **A network, a modem or a printer.** There are two serial ports, with nothing on the end of them. AppleTalk starts, and finds nobody.
- The slot, and what went in it : the Apple IIe card, and a 68882 for floating point. Programs that need one say so.
- A second floppy drive. The LC had only one inside too.
- A microphone.
- Gamepads. The Mac had none of its own.
- The keyboard's lights.
- Reading files straight from the SD card. They have to be in a disk's image.

## What differs

- **Floppies are quicker.** There is always a byte ready, so a disk takes seconds, not a minute. Copy protection which measured that won't work, and nor will what isn't in an image : strange sectors, and the 12 bytes that Apple's disks have with each sector, which are only read from DiskCopy files.
- **Hard disks are quicker**, by our own driver, if the image is of a volume by itself.
- **The colour of a line between two others** : the Mac's picture is made half as big again, so every second line and column of the display is mixed from its neighbours.
- What the V8 and the other chips take from the processor's time is about right, not exact. Nothing is known to need more.
- A bus error that a program puts right by itself, instead of doing the instruction again, isn't believed. Nothing is known to.
- A wrong checksum in a disk's sector, which a real one could write, isn't kept.

## What isn't known

- **It has never run on a board**, so its speed there isn't known.
- **Nobody has listened to it.** The sound was only measured.
- Floppies made by a real Mac, and starting from a floppy, haven't been tried.
- Only System 7.5 has.
