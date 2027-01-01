# The tests

| | |
| --- | --- |
| `make -C source/components/cpu68020/test` | The processor, against Musashi. A minute or two. Do it if the processor changes |
| `make -C source/components/disk/test` | The floppy drive and its controller : each kind of disk is copied through them. A few seconds |
| `python3 source/tests/maclc/run.py` | What the PC version does without its ROM. A few seconds |
| `python3 source/tests/maclc/run.py <disk>` | And the whole Mac : it starts System 7.5 from a copy of that disk, formats an 800K and a 1.44M floppy, copies SimpleText to each, and compares it. 15 seconds. It needs the ROM in `build/roms` |

GitHub runs the first three. It can't do the last, as it has no ROM.

The last one clicks on places, so it needs the owner's System 7.5 disk, with its windows where they were.

## Trying something

```
SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy build/maclc -storage mycard -disk0 /software/apple-macintosh-lc/System7.5.dsk -speed 0 -frames 9000 -do "3000:key28,8300:at600/45,8310:click,8322:click" -screenshot 1.ppm -wav 1.wav
```

`-do` is a list of frames and what to do then : `key<USB code>`, `down` and `up`, `click`, `press`, `let`, and `at<x>/<y>` to put the pointer anywhere. The Finder is ready at about frame 8200, after Return at 3000. Both drivers are dummies so that there is no window and no sound, but both are still made.

## Comparing with MAME

`maclc -hard1 <disk>`, with the Egret's ROMs. A Lua script can put the same thing in the video memory of both and save the picture, which was how the 16 bit colours were checked.
