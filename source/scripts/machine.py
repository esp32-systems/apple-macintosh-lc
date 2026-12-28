#!/usr/bin/env python3
# *******************************************************************************************
# *******************************************************************************************
#
#       Name :      machine.py
#       Purpose :   What belongs to the Macintosh in control.py.
#       Date :      28th December 2026
#       Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
#
# *******************************************************************************************
# *******************************************************************************************
#
#       control.py is the same in every emulator. The settings, and what they do, are at its start.
#
# *******************************************************************************************
# *******************************************************************************************

import struct,time
from control import *

NAME = "the Macintosh"
GREETING = "MACCONTROL"
ROMS = "apple-macintosh-lc"
HAS = "sound network profile regs type mouse"
FRAME_RATE = 15667200 / 260469   # 60.15 frames a second
REGISTERS = ["D{0}".format(i) for i in range(8)] + ["A{0}".format(i) for i in range(8)] + ["PC","SR"]
REGISTER_ROW = [8,8,2]
FLAGS = ("SR","T-S--III---XNZVC")
ADDRESS_DIGITS = 6
TYPING = (7,0)

@Command("reset [cold]","reset, or as if it had been switched off",words = (0,1))
def ResetCommand(link,storage,words,args):
    link.Command("RESET","1" if words else "0")

@Command("turbo [n]","the CPU's speed, 1 to 8 times",words = (0,1))
def TurboCommand(link,storage,words,args):
    wanted,now = [ int(n,16) for n in link.Command("TURBO",*words).split() ]
    print("The CPU : {0} times".format(wanted) + (", but there is only time for {0}".format(now) if now != wanted else ""))

@Command("dis [address] [count]","disassemble (default : from the PC)","memory",words = (0,2))
def DisCommand(link,storage,words,args):
    address = Number(words[0]) if words else int(link.Command("REGS").split()[16],16)
    for i in range(Number(words[1]) if len(words) > 1 else 20):
        after,text = link.Command("DIS","{0:X}".format(address)).split(" ",1)
        print("{0:06X}  {1}".format(address,text.replace("_"," ")))
        address = int(after,16)

@Command("build [megabytes] [512 | 640]","the memory, and the monitor, from reset cold",words = (0,2))
def BuildCommand(link,storage,words,args):
    if len(words) > 1: words[1] = "2" if words[1] == "512" else "6"
    ram,monitor = [ int(n,16) for n in link.Command("BUILD",*[ "{0:X}".format(int(w)) for w in words ]).split() ]
    print("{0}M of RAM, and a monitor of {1}{2}".format(ram,"512 x 384" if monitor == 2 else "640 x 480"," : from reset cold" if words else ""))

@Command("drive [disk] [file]","the hard disks, 0 to 6 : what is in one, or put one in, or - for none. Then reset cold","media",words = (0,2))
def DriveCommand(link,storage,words,args):
    for drive in [ int(words[0]) ] if words else range(7):
        name = link.Command("DRIVE","{0:X}".format(drive),*[ Name(w) for w in words[1:] ],timeout = 60)
        print("Hard disk {0} : {1}".format(drive,bytes.fromhex(name).decode("utf-8") or "none"))

@Command("floppy [file]","the floppy drive : what is in it, or put one in, or - for none","media",words = (0,1))
def FloppyCommand(link,storage,words,args):
    print("Floppy : " + (bytes.fromhex(link.Command("FLOPPY",*[ Name(w) for w in words ],timeout = 60)).decode("utf-8") or "none"))
