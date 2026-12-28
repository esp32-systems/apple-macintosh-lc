# Macintosh LC

An emulator of the Apple Macintosh LC, from 1990, for the Olimex ESP32-P4-PC board and the PC.

It starts System 7.5 from an image of a hard disk, in 256 colours, with sound, the keyboard and mouse, and floppy disks that it reads, writes and formats. **It needs the LC's ROM and a system disk**, which are Apple's and aren't here : [about them](documents/roms.md).

It hasn't been tried on a board yet. The PC version has.

| | |
| --- | --- |
| [Installing it](documents/install.md) | On the board, Linux or Windows |
| [Using it](documents/usage.md) | The keys, the menu, disks, the debugger, and building it |
| [The ROM and system disks](documents/roms.md) | What it needs, and where that goes |
| [Enhancements](documents/enhancements.md) | What a real one hasn't got |
| [Limits](documents/limits.md) | What it doesn't do |
| [What it was checked with](documents/validation.md) | |
| [Controlling it](documents/control.md) | From a PC, with `control.py` |
| [To do](documents/todo.md) | |

`documents/components` describes the parts, and `documents/development` how it is worked on.

By Paul Robson and claude.ai. The licence is MIT : see [LICENSE](LICENSE), and [NOTICE](NOTICE) for the parts by others.
