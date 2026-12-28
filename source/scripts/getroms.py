# *******************************************************************************************
# *******************************************************************************************
#
#       Name :      getroms.py
#       Purpose :   Finds the Macintosh LC's ROM in a directory, and copies it to where the emulator looks.
#       Date :      28th December 2026
#       Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
#
# *******************************************************************************************
# *******************************************************************************************
#
#       python3 getroms.py <directory> [to]
#
#       It goes by what is in each file, not its name, so any copy will do. The second is build/roms/apple-macintosh-lc if not
#       given, where the PC's emulator looks as well as in /systems/roms/apple-macintosh-lc on its storage. "control.py roms" sends it from
#       there to the SD card. See documents/roms.md.
#
import hashlib,os,sys

TARGET = os.path.join(os.path.dirname(os.path.abspath(__file__)),"../../build/roms/apple-macintosh-lc")
ROMS = {                                                                        # SHA-256 of each
    "350eacf0.rom":"129391cc72f84c2b321709cad8281e30a45e50b3cf6e7afe7434c4d32c7b9d5b",
}
MOST = 0x80000

if len(sys.argv) < 2 or not os.path.isdir(sys.argv[1]): sys.exit("getroms.py <directory> [to]")
target = sys.argv[2] if len(sys.argv) > 2 else TARGET
found = {}
for directory,_,names in os.walk(sys.argv[1]):
    for name in names:
        path = os.path.join(directory,name)
        if not os.path.isfile(path) or os.path.getsize(path) > MOST: continue
        with open(path,"rb") as f: data = f.read()
        found[hashlib.sha256(data).hexdigest()] = data
os.makedirs(target,exist_ok = True)
bad = 0
for name,sha in ROMS.items():
    if sha not in found:
        print("{0} isn't there".format(name));bad += 1
        continue
    with open(os.path.join(target,name),"wb") as f: f.write(found[sha])
print("{0} of {1} ROMs, in {2}".format(len(ROMS) - bad,len(ROMS),os.path.normpath(target)))
sys.exit(1 if bad else 0)
