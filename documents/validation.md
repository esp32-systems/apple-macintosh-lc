# What was tried

28th December 2026, on the PC, but for what the next part says.

## On the board

29th December 2026. System 7.5 starts from its hard disk, up to its notice that the Mac wasn't shut down properly, at full speed : 60 frames a second, all of them drawn, with the first core 40% busy. The menu opens. **No program or game has been tried there, nor the mouse, the keyboard, or floppies, and nobody has listened to it.**

## The processor

Against Musashi, with random instructions : 3.3 million of the 68020's and 770,000 of the 68000's, and none is wrong. 108 checks of its exceptions, and none is wrong.

## The Mac

System 7.5 starts from a hard disk to the Finder. These work : menus, windows, the clock, the Monitors control panel in 256 colours, the Calculator, Jigsaw Puzzle, and SimpleText.

Five games were played a little, by a script :

| | |
| --- | --- |
| Dark Castle | Two rooms : walks, throws, jumps, dies, and starts again |
| Maelstrom | Flew, turned and shot : 1,500 points |
| Rescue! | A whole game, lost |
| Falcon | Took off, and climbed to 1,800 feet |
| Oregon Trail | Shopped, and got to Independence |

## The picture

512 x 384 in 16 bit colour, with the same words in the video memory, is the same as MAME's in all 196,608 pixels.

## Sound

**Measured in recordings, not heard.** The notes of the chime are within 0.05% of those in MAME's recording of it, and its loudest point is the same. In a minute or so of each game there was nothing that looked like a fault but a few quiet places of 5 to 30ms in Maelstrom, and one of 10 to 15ms in Falcon and in Dark Castle.

## Floppies

Each kind of disk was copied through the controller a byte at a time, and the copy is the same (`development/tests.md`). With System 7.5 :

| | |
| --- | --- |
| Formatted from blank | 800K, 1.44M, and 720K for DOS |
| Files copied to, then compared with the hard disk's | 800K and 1.44M. The same, except for one byte in the header of some resource files, which the Finder keeps its own notes in |
| A program was run from | 400K and 800K |
| Read | A DiskCopy 4.2 file, and a 720K disk made on Linux, which Linux also found nothing wrong with after the Mac formatted one |

The images were all made here. None is from a real Mac's disk.

## Speed

On the PC, about 38 times real speed. Asked for a turbo of 8 when there wasn't time, it did what it could, and the Mac's clock was still right.

## The Windows version

It builds, and under Wine it drew the same picture as the Linux one, to the pixel. It hasn't been tried on Windows.
