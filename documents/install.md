# Installing the Macintosh LC emulator

The emulator runs on the Olimex ESP32-P4-PC board, or on a Windows or Linux PC. It also needs the Macintosh LC's ROM and a disk with a system on it, which aren't included : see `roms.md`.

## Installing it on the board

You need the file `apple-macintosh-lc-board.bin`. You copy it to the board over USB with a program called esptool.

1. Go to https://github.com/espressif/esptool/releases and download the file for your computer. Its name includes `windows`, `linux` or `macos`.
2. Unpack it into a folder, and copy `apple-macintosh-lc-board.bin` into the folder that contains the esptool program.
3. Plug a USB cable into your PC and the board's USB-C socket.
4. Open a terminal in that folder. On Windows, open the folder in Explorer, type `cmd` in the address bar and press Enter.
5. On Windows, type:

   ```
   esptool.exe write-flash 0 apple-macintosh-lc-board.bin
   ```

   On Linux or a Mac, type:

   ```
   ./esptool write-flash 0 apple-macintosh-lc-board.bin
   ```

When it has finished, the board restarts and runs the emulator.

If you build it yourself, the file is `source/maclc/build/board/p4/firmware.factory.bin`.

### Adding the ROM and a disk

1. Put the board's SD card in your PC.
2. Create a folder on it called `systems`, inside that one called `roms`, and inside that one called `apple-macintosh-lc`.
3. Copy the ROM into the `apple-macintosh-lc` folder. It must be called `350eacf0.rom`.
4. Copy your disk images into the `apple-macintosh-lc` folder.
5. Put the card back in the board and restart it. If the ROM is missing or is the wrong size, the screen says so.
6. Press Print Screen for the menu, choose "Hard disk 0" and then your disk. Then choose "Off and on again".

It remembers the disk from then on.

### Updating

Copy the newer `apple-macintosh-lc-board.bin` to the board in the same way. This doesn't change the SD card, so you keep your ROM, disks and settings.

### If it doesn't work

**esptool can't find the board.** Check that the cable is in the USB-C socket, and that it isn't a cable that only charges. If it still fails, tell esptool which port to use, by putting `--port COM3` (or whichever it is) before `write-flash`. On Windows, Device Manager shows this under "Ports".

**Linux says "Permission denied".** Type the command below, then log out and log in again:

```
sudo usermod -aG dialout $USER
```

**The port is busy.** Close any other program that is using the board, such as a serial terminal.

**The Mac shows a disk with a question mark.** It has no disk with a system on it. Choose one in the menu, then "Off and on again".

## Installing it on Windows

There is nothing to install: the emulator runs from its own folder.

1. Unpack the Windows download into a folder, such as `C:\maclc`. Keep `maclc.exe` and `SDL3.dll` together.
2. In that folder, create a folder called `systems`, inside that one called `roms`, and inside that one called `apple-macintosh-lc`.
3. Copy the ROM into the `apple-macintosh-lc` folder with the name `350eacf0.rom`, and your disk images into `apple-macintosh-lc`.
4. Double-click `maclc.exe`. Press Print Screen or F12 for the menu, and choose the disk.

## Installing it on Linux

Unpack the Linux download, and add the ROM and disks to its folder in the same way. Then run `./maclc` in that folder. It needs Ubuntu 24.04, or something as new.

`usage.md` has the keys.
