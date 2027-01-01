# Changes

## 1st January 2027 : version 1.1

- **On the SD card, everything but the ROMs is in `/software/apple-macintosh-lc`**, which was `/apple-macintosh-lc`. Move yours, or it won't find them. That is the games, the disks, and the settings. The ROMs stay in `/systems/roms/apple-macintosh-lc`.
- **The function keys are the computer's own again** : of those that controlled the emulator only Ctrl-F12 (turbo) is left, and the rest is in the menu (Print Screen).
- **On the PC, a file is started by its name by itself**, as the last thing on the line. `-start` is for one on the storage. `usage.md` has them.
- The parts that the emulators have in common are in one place, https://github.com/esp32-systems/components, as `source/shared`. Nothing is different to use. A `git clone` needs `--recurse-submodules`, or the first `make` fetches it.

## 29th December 2026 : version 1.0

- **The first version.** A Macintosh LC : its 68020, V8, Egret, sound, SCSI and floppies, two monitors, a menu and a debugger.
- **On the SD card**, its ROM is in `/systems/roms/apple-macintosh-lc`, and so can its System disk be. Its other disks are in `/apple-macintosh-lc`.
- **The lists of files show everything.** Those that can't be used are grey, after the rest.
- **A quick tap of Scroll Lock always stops it for the debugger**, and quick taps of the debugger's own keys work too. One that was let go before the debugger looked was missed.
