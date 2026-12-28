#!/usr/bin/env python3
# *******************************************************************************************
#
#       Name :      make.py
#       Purpose :   Assemble driver.s (needs clang, and its llvm-objcopy) into ../src/driver.h
#       Date :      28th December 2026
#       Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
#
# *******************************************************************************************
import os,struct,subprocess,tempfile
here = os.path.dirname(os.path.abspath(__file__))
with tempfile.TemporaryDirectory() as d:
    obj = os.path.join(d,"driver.o")
    subprocess.run(["clang","--target=m68k-unknown-linux-gnu","-mcpu=M68020","-c",os.path.join(here,"driver.s"),"-o",obj],check = True)
    e = open(obj,"rb").read()
at,size,count = struct.unpack(">I",e[32:36])[0],*struct.unpack(">HH",e[46:50])
sections = [ struct.unpack(">10I",e[at + i * size:at + i * size + 40]) for i in range(count) ]
text = [ e[s[4]:s[4] + s[5]] for s in sections if s[1] == 1 and s[2] & 4 and s[5] ][0]
assert not [ s for s in sections if s[1] == 4 and s[5] ],"It has relocations"
with open(os.path.join(here,"../src/driver.h"),"w") as f:
    f.write("//\n//      Made by driver/make.py, from driver/driver.s\n//\nstatic const uint8_t driver[{0}] = {{\n".format(len(text)))
    for i in range(0,len(text),16): f.write("    "+",".join("0x{0:02X}".format(b) for b in text[i:i + 16])+",\n")
    f.write("};\n")
print(len(text),"bytes")
