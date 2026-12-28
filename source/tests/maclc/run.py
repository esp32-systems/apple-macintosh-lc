#!/usr/bin/env python3
# *******************************************************************************************
# *******************************************************************************************
#
#       Name :      run.py
#       Purpose :   Tests the PC version, through control.py's link
#       Date :      28th December 2026
#       Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
#
# *******************************************************************************************
# *******************************************************************************************
#
#       python3 run.py [System 7.5's disk]
#
#       With nothing it needs only build/maclc : what it does without its ROM. With the ROM in build/roms and a disk (it uses a
#       copy) it starts the Mac, formats floppies on it, copies a file to one and compares it. documents/development/tests.md
#
import os,shutil,subprocess,sys,tempfile,time

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.join(HERE,"../../..")
sys.dont_write_bytecode = True
sys.path.insert(0,os.path.join(ROOT,"source/scripts"))
import control

PORT = 7391
NAME = "apple-macintosh-lc"
ROM = os.path.join(ROOT,"build/roms",NAME,"350eacf0.rom")
MODIFIER,Y = "8","1C"                                                           # Command, and the Y key
checks = wrong = 0

def Check(what,ok):
    global checks,wrong
    checks += 1
    if not ok: wrong += 1
    print("{0} {1}".format("     " if ok else "WRONG",what),flush = True)

class Mac:
    def __init__(self,program,storage,*options):
        environment = dict(os.environ,SDL_VIDEODRIVER = "dummy",SDL_AUDIODRIVER = "dummy")
        self.log = os.path.join(storage,"log.txt")
        self.process = subprocess.Popen([ program,"-storage",storage,"-speed","0","-control",str(PORT),*options ],stdout = open(self.log,"w"),stderr = subprocess.STDOUT,env = environment)
        time.sleep(1)
        self.link = control.Link("tcp:localhost:{0}".format(PORT))
    def Command(self,*words): return self.link.Command(*words)
    def Run(self,frames):
        self.Command("RUN","{0:X}".format(frames))
        while int(self.Command("STATUS").split()[1],16): time.sleep(0.01)
    def Button(self,on): self.Command("MOUSE","0","0","1" if on else "0");self.Run(6)
    def At(self,x,y):                                                           # The Mac's own idea of where the pointer is
        where = "{0:04X}{1:04X}".format(y,x)
        self.Command("POKE","828",where);self.Command("POKE","82C",where);self.Command("POKE","8CE","FF");self.Run(4)
    def Click(self,x,y,times = 1):
        self.At(x,y)
        for i in range(times): self.Button(True);self.Button(False)
    def Floppy(self,name = None): return bytes.fromhex(self.Command("FLOPPY",*([ name.encode().hex() ] if name else []))).decode()
    def Close(self):
        self.process.terminate();self.process.wait()                             # (Then its log is all there)

def Blank(path,size):
    with open(path,"wb") as f: f.truncate(size)

def WithoutROM(directory):
    program = os.path.join(directory,"alone","maclc")                           # Away from build/roms
    storage = os.path.join(directory,"empty")
    os.makedirs(os.path.dirname(program));os.makedirs(storage)
    shutil.copy(os.path.join(ROOT,"build/maclc"),program)
    Check("--help",b"-floppy" in subprocess.run([ program,"--help" ],stdout = subprocess.PIPE,stderr = subprocess.STDOUT).stdout)
    mac = Mac(program,storage)
    try:
        Check("it waits for its ROM","1 0 0" in mac.Command("STATUS"))
        if os.path.isfile(ROM):
            shutil.copytree(os.path.dirname(ROM),os.path.join(storage,"systems","roms",NAME))
            time.sleep(3)
            Check("and starts when it comes","1 0 0" not in mac.Command("STATUS"))
    finally: mac.Close()
    with open(mac.log) as f: Check("and had said where it goes","/systems/roms/" + NAME in f.read())

def Forks(path):                                                                # On an HFS disk's image, the two forks of every file of each name
    data = open(path,"rb").read()
    start = 0
    N = lambda b:int.from_bytes(b,"big")
    if data[:2] == b"ER":
        for i in range(1,64):
            entry = data[i * 512:i * 512 + 512]
            if entry[:2] == b"PM" and entry[48:57] == b"Apple_HFS": start = N(entry[8:12]) * 512
    volume = data[start + 1024:start + 1536]
    if volume[:2] != b"BD": return {}
    size,first = N(volume[20:24]),start + N(volume[28:30]) * 512
    def Fork(extents,length):                                                   # Only the first three pieces
        whole = b"".join(data[first + N(extents[i:i + 2]) * size:first + (N(extents[i:i + 2]) + N(extents[i + 2:i + 4])) * size] for i in (0,4,8))
        return whole[:length] if len(whole) >= length else None
    catalogue = Fork(volume[0x96:0xA2],N(volume[0x92:0x96]))
    files,node = {},N(catalogue[24:28])
    while node:
        page = catalogue[node * 512:node * 512 + 512]
        for i in range(N(page[10:12])):
            at = N(page[510 - 2 * i:512 - 2 * i])
            record = at + ((page[at] + 2) & ~1)
            if page[record] == 2:
                files.setdefault(page[at + 7:at + 7 + page[at + 6]].decode("mac_roman"),[]).append((Fork(page[record + 74:record + 86],N(page[record + 26:record + 30])),Fork(page[record + 86:record + 98],N(page[record + 36:record + 40]))))
        node = N(page[:4])
    return files

def WholeMac(directory,disk):
    storage = os.path.join(directory,"card")
    os.makedirs(os.path.join(storage,NAME))
    shutil.copy(disk,os.path.join(storage,NAME,"system.dsk"))
    for name,size in (("800.img",819200),("1440.img",1474560)): Blank(os.path.join(storage,name),size)
    mac = Mac(os.path.join(ROOT,"build/maclc"),storage,"-disk0","/" + NAME + "/system.dsk")
    try:
        mac.Command("PAUSE")
        mac.Run(3000);mac.Command("KEYS","0","28");mac.Run(4);mac.Command("KEYS","0");mac.Run(6000) # It may say it wasn't shut down
        original = Forks(disk)
        for name in ("800.img","1440.img"):
            mac.Floppy("/" + name);mac.Run(400)
            mac.Click(452,231);mac.Run(300);mac.Click(415,168);mac.Run(3500)    # Initialize, and Continue
            if name == "800.img": mac.Click(600,45,2);mac.Run(400)              # The hard disk's window
            mac.At(340,240);mac.Button(True);mac.At(400,200);mac.At(600,95);mac.Button(False);mac.Run(1500) # SimpleText
            mac.Click(600,90);mac.Run(20)
            mac.Command("KEYS",MODIFIER,Y);mac.Run(4);mac.Command("KEYS","0");mac.Run(400)
            Check(name + " is put away",mac.Floppy() == "")
            files = Forks(os.path.join(storage,name))
            Check(name + " was formatted","Desktop" in files)
            Check(name + " has a copy that is the same","SimpleText" in files and files["SimpleText"][0] in original["SimpleText"])
    finally: mac.Close()

with tempfile.TemporaryDirectory(dir = os.path.join(ROOT,"build")) as directory:
    WithoutROM(directory)
    if len(sys.argv) > 1 and os.path.isfile(ROM): WholeMac(directory,sys.argv[1])
    else: print("      (The rest needs the ROM, and a disk)")
print("{0} checks, {1} wrong".format(checks,wrong))
sys.exit(1 if wrong else 0)
