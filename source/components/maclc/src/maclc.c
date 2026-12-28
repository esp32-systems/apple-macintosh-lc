// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      maclc.c
//      Purpose :   The V8 : the memory map, the pseudo-VIA, the palette and the picture, and time.
//      Date :      28th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      The V8 looks at bits 0 to 23 of an address, and bit 31 :
//
//      000000  RAM (the ROM is here at reset)                  F10000  SCSI, and for DMA F06000 and F12000
//      800000  The 2MB on the board, always                    F14000  ASC, the sound
//      A00000  ROM                                             F16000  SWIM, the floppy
//      F00000  VIA                                             F24000  Ariel, the palette
//      F04000  SCC, the serial ports                           F26000  The pseudo-VIA
//      80000000 up : expansion slots. Nothing is there         F28000  The emulator's disk driver (not a real one's)
//                                                              F40000  Video RAM
//

#include <stdlib.h>
#include "maclc_module.h"
#include "egret_module.h"
#include "disk_module.h"
#ifdef CPU_DEBUGGER
#include "cpu_debugger.h"
#endif
#ifndef RUNTIME
#include "esp_heap_caps.h"
#endif

MACHINE mac;
static uint32_t wantedSIMM = 0x800000;
static int wantedMonitor = 6;
static int64_t viaDue,blankEnds;
static uint8_t arielAddress,arielControl,arielKey,arielPart,arielColour[3];

#define VIATIME()           ((uint64_t)MACTime() / MAC_VIA_CYCLES)

// *******************************************************************************************
//
//                                      Interrupts and time
//
// *******************************************************************************************

int64_t MACTime(void) { return mac.cpuTime + ((mac.runsTo == 0) ? 0 : (cpu.given - CPUCyclesLeft()) / MACGetTurbo()); }

static void _Recalculate(void) {
    uint8_t *p = mac.pseudo;
    if (~p[2] & 0x78 & p[0x12]) p[3] |= 2; else p[3] &= ~2;
    if (p[3] & p[0x13] & 0x1B) p[3] |= 0x80; else p[3] &= ~0x80;
}

void MACSetLine(uint8_t mask,bool on) {
    const uint8_t was = mac.pseudo[3];
    if (on) mac.pseudo[3] |= mask; else mac.pseudo[3] &= ~mask;
    if (mac.pseudo[3] != was) { _Recalculate();MACLook(); }
}

void MACLook(void) {
    const uint64_t now = VIATIME();
    const bool via = VIAInterrupt(&mac.via,now);
    const uint32_t next = VIACyclesToInterrupt(&mac.via,now);
    viaDue = via ? MAC_NEVER : (int64_t)(now + next) * MAC_VIA_CYCLES;
    CPUSetIRQ((mac.pseudo[3] & 0x80) ? 2 : via ? 1 : 0);
    if (mac.runsTo != 0 && (viaDue < mac.runsTo || EGRNext() < mac.runsTo || ASCNext() < mac.runsTo)) CPUEndSoon();
}

static void _EgretChanged(void) {
    VIASetPortInputs(&mac.via,VIA_PORT_B,EGRIsAsking() ? 0 : 8,VIATIME());
    MACLook();
}

static void _RunTo(int64_t end) {
    while (mac.cpuTime < end) {
        int64_t next = end;
        if (viaDue < next) next = viaDue;
        if (EGRNext() < next) next = EGRNext();
        if (ASCNext() < next) next = ASCNext();
        if (next > mac.cpuTime) {
            mac.runsTo = next;
            static int spare = 0;                                                   // Of its cycles, less than a real one
            const int turbo = MACGetTurbo();
            spare += CPUExecute((int)(next - mac.cpuTime) * turbo);
            mac.cpuTime += spare / turbo;spare %= turbo;mac.runsTo = 0;
        }
        if (EGRNext() <= mac.cpuTime) EGRRun(mac.cpuTime,VIATIME());
        if (ASCNext() <= mac.cpuTime) ASCRun(mac.cpuTime);
        if (viaDue <= mac.cpuTime) MACLook();
        if (EGRWantsReset()) MACReset(false);
    }
}

void MACRunFrame(void) {
    #ifdef CPU_DEBUGGER
    DBGNewFrame();
    #endif
    const int64_t end = mac.cpuTime - mac.cpuTime % MAC_FRAME + MAC_FRAME;
    mac.pseudo[2] &= ~0x40;_Recalculate();MACLook();                                // The display has got to its end
    _RunTo(end - MAC_FRAME * 11 / 12);
    mac.pseudo[2] |= 0x40;_Recalculate();MACLook();
    _RunTo(end - MAC_FRAME / 2);
    VIASetControlLine(&mac.via,VIA_CA1,false,VIATIME());MACLook();
    _RunTo(end);
    VIASetControlLine(&mac.via,VIA_CA1,true,VIATIME());MACLook();
    ASCRun(mac.cpuTime);
    ADBFrame();
    if (++mac.frames % 60 == 0) EGRSecond(mac.cpuTime); else EGRRun(mac.cpuTime,VIATIME());
}

// *******************************************************************************************
//
//                                          The map
//
// *******************************************************************************************

static void _MapRAM(void) {
    static const uint32_t sizes[] = { 0,0x200000,0x400000,0x800000 };
    uint8_t *board = mac.ram + mac.simmSize;
    const int which = mac.ramConfig >> 6;
    uint32_t direct = 0;
    CPUSetPages(0,0xA0,NULL,NULL);
    CPUSetPages(0x80,MAC_BOARD_RAM >> 16,board,board);
    if (which != 0 && mac.simmSize != 0) { CPUSetPages(0,mac.simmSize >> 16,mac.ram,mac.ram);direct = mac.simmSize; }
    if (which != 3) {
        CPUSetPages(sizes[which] >> 16,MAC_BOARD_RAM >> 16,board,board);
        if (sizes[which] == direct && direct == mac.simmSize) direct += MAC_BOARD_RAM;
    } else if (direct == 0x800000) direct += MAC_BOARD_RAM;
    CPUSetModel(false,direct);CPUShowChip(true);
}

static void _EndOverlay(void) {
    mac.overlay = false;mac.ramConfig = 0xC0;
    CPUSetPages(0xA0,8,mac.rom,NULL);CPUSetPages(0xA8,8,mac.rom,NULL);
    _MapRAM();
}
static void _Code(uint32_t a) { if (mac.overlay && (a >> 20) == 0xA) _EndOverlay(); }

static uint8_t _ReadPseudo(int reg) {
    const uint8_t v = mac.pseudo[reg];
    switch (reg) {
        case 0x01 : return mac.ramConfig | 4;
        case 0x10 : return (v & ~0x38) | (mac.monitor << 3);
        case 0x12 : case 0x13 : return v & 0x7F;
        default   : return v;
    }
}

static void _WritePseudo(int reg,uint8_t d) {
    uint8_t *r = &mac.pseudo[reg];
    switch (reg) {
        case 0x00 : *r = d;cpu.noBus = (d & 8) ? 0x80000000 : 0;return;             // 32 bit addresses, or 24
        case 0x01 : if (mac.ramConfig != d) { mac.ramConfig = d;if (!mac.overlay) _MapRAM(); }return;
        case 0x02 : *r |= d & 0x40;break;
        case 0x03 : *r &= ~(d & 0x6F);break;                                        // (The sound's goes when it is dealt with)
        case 0x12 : case 0x13 : if (d & 0x80) *r |= d & 0x7F; else *r &= ~d;break;
        default   : *r = d;return;
    }
    _Recalculate();MACLook();
}

static uint8_t _ReadAriel(int reg) {
    if (reg == 0) { arielPart = 0;return arielAddress; }
    if (reg == 2) return arielControl;
    if (reg == 3) return arielKey;
    const uint8_t v = mac.palette[arielAddress] >> (16 - arielPart * 8);
    if (++arielPart == 3) { arielPart = 0;arielAddress++; }
    return v;
}

static void _WriteAriel(int reg,uint8_t d) {
    if (reg == 0) { arielAddress = d;arielPart = 0; }
    if (reg == 2) arielControl = d;
    if (reg == 3) arielKey = d;
    if (reg != 1) return;
    arielColour[arielPart++] = d;
    if (arielPart == 3) { mac.palette[arielAddress++] = (arielColour[0] << 16) | (arielColour[1] << 8) | arielColour[2];arielPart = 0; }
}

static uint8_t _ReadIO(uint32_t a) {
    switch ((a >> 13) & 0x1F) {
        case 0x00 : { CPUTakeCycles(MAC_VIA_CYCLES * MACGetTurbo());const uint8_t v = VIARead(&mac.via,(a >> 9) & 15,VIATIME());MACLook();return v; }
        case 0x02 : return SCCRead((a >> 1) & 3);
        case 0x03 : case 0x09 : return SCSReadDMA();
        case 0x08 : return ((a >> 4) & 7) == 6 && (a & 0x200) ? SCSReadDMA() : SCSRead((a >> 4) & 7);
        case 0x0A : ASCRun(MACTime());return ASCRead(a & 0xFFF);
        case 0x0B : CPUTakeCycles(5);return SWMRead((a >> 9) & 15);
        case 0x12 : return _ReadAriel(a & 3);
        case 0x13 : return _ReadPseudo(a & 0x1F);
        case 0x14 : return DSKReadPort(a & 15);                                     // (Not a real one's)
        default   : return 0;
    }
}

static void _WriteIO(uint32_t a,uint8_t d) {
    switch ((a >> 13) & 0x1F) {
        case 0x00 : {
            const int reg = (a >> 9) & 15;
            CPUTakeCycles(MAC_VIA_CYCLES * MACGetTurbo());
            VIAWrite(&mac.via,reg,d,VIATIME());
            if (reg == VIA_ORB || reg == VIA_DDRB) EGRPortB(mac.via.orB & mac.via.ddrB,MACTime());
            MACLook();
            break;
        }
        case 0x02 : SCCWrite((a >> 1) & 3,d);break;
        case 0x03 : case 0x09 : SCSWriteDMA(d);break;
        case 0x08 : if (((a >> 4) & 7) == 0 && (a & 0x200)) SCSWriteDMA(d); else SCSWrite((a >> 4) & 7,d);break;
        case 0x0A : ASCRun(MACTime());ASCWrite(a & 0xFFF,d);MACLook();break;
        case 0x0B : CPUTakeCycles(5);SWMWrite((a >> 9) & 15,d);break;
        case 0x12 : _WriteAriel(a & 3,d);break;
        case 0x13 : _WritePseudo(a & 0x1F,d);break;
        case 0x14 : DSKWritePort(a & 15,d);break;
        default   : break;
    }
}

//
//      For the disk driver : bytes in the Mac's order, to and from its RAM.
//
void MACCopyTo(uint32_t a,const uint8_t *from,int size) {
    for (;size > 0;) {
        a &= CPU_ADDRESS;
        int n = 0x10000 - (a & 0xFFFF);
        if (n > size) n = size;
        uint8_t *p = (a < cpu.limit) ? cpu.chip + (a & 0xFF0000) : cpu.writePage[a >> 16];
        if (p != NULL) for (int i = 0,to = a & 0xFFFF;i < n;i++,to++) p[to ^ 1] = from[i];
        a += n;from += n;size -= n;
    }
}
void MACCopyFrom(uint8_t *to,uint32_t a,int size) { for (;size > 0;size--) *to++ = CPURead(a++,1); }

//
//      Chips on one half of the bus are asked once for a word : its top byte is theirs. The rest are bytes.
//
static bool _IsHalf(uint32_t a) { const int n = (a >> 13) & 0x1F;return n == 0 || n == 2 || n == 8 || n == 0xB; }

static uint32_t _Read(uint32_t a,int size) {
    if ((a >> 20) == 0xA) { if (mac.overlay) _EndOverlay();return CPURead(a & 0xAFFFFF,size); }
    if ((a >> 18) != 0xF00000 >> 18) return 0;
    if (size == 1) return _ReadIO(a);
    if (size == 4) { const uint32_t h = _Read(a,2);return (h << 16) | _Read(a + 2,2); }
    const uint32_t h = _ReadIO(a);
    return (h << 8) | (_IsHalf(a) ? h : _ReadIO(a + 1));
}

static void _Write(uint32_t a,uint32_t d,int size) {
    if ((a >> 18) != 0xF00000 >> 18) return;
    if (size == 1) { _WriteIO(a,d);return; }
    if (size == 4) { _Write(a,d >> 16,2);_Write(a + 2,d & 0xFFFF,2);return; }
    _WriteIO(a,d >> 8);
    if (!_IsHalf(a)) _WriteIO(a + 1,d);
}

// *******************************************************************************************
//
//                                          The picture
//
// *******************************************************************************************

int MACWidth(void) { return (mac.monitor == 2) ? 512 : 640; }
int MACHeight(void) { return (mac.monitor == 2) ? 384 : 480; }

void MACDrawLine(int y,uint8_t *bgr) {
    const int width = MACWidth(),depth = mac.pseudo[0x10] & 7;
    if (depth >= 4) {
        const uint16_t *p = (uint16_t *)(mac.vram + y * width * 2);
        for (int x = 0;x < width;x++,bgr += 3) {
            const uint16_t v = *p++;
            const int r = (v >> 10) & 31,g = (v >> 5) & 31,b = v & 31;
            bgr[0] = (b << 3) | (b >> 2);bgr[1] = (g << 3) | (g >> 2);bgr[2] = (r << 3) | (r >> 2);
        }
        return;
    }
    const uint8_t *p = mac.vram + y * 1024;
    const int bits = 1 << depth,first = (0xFF00 >> bits) & 0xFF,rest = 0xFF >> bits;
    for (int x = 0,at = 0;x < width;at++) {
        uint8_t v = p[at ^ 1];
        for (int n = 0;n < 8;n += bits,x++,v <<= bits) {
            const uint32_t c = mac.palette[(depth == 3) ? v : (v & first) | rest];
            *bgr++ = c;*bgr++ = c >> 8;*bgr++ = c >> 16;
        }
    }
}

// *******************************************************************************************
//
//                                      Starting and reset
//
// *******************************************************************************************

#define SPARE               (0x4000)                                                // The CPU can run a little way off the end

static uint8_t *_Allocate(uint32_t size) {
    #ifdef RUNTIME
    return calloc(1,size + SPARE);
    #else
    return heap_caps_aligned_calloc(64,1,size + SPARE,MALLOC_CAP_SPIRAM);
    #endif
}

static void _ResetDevices(void) {                                                   // RESET
    ASCReset();SCCReset();SWMReset();SCSReset();
}

int MACGetMonitor(void) { return wantedMonitor; }
void MACSetMonitor(int which) { wantedMonitor = (which == 2) ? 2 : 6; }
int MACGetRAM(void) { return (wantedSIMM + MAC_BOARD_RAM) >> 20; }
bool MACSetRAM(int megabytes) {
    if (megabytes != 2 && megabytes != 4 && megabytes != 6 && megabytes != 10) return false;
    wantedSIMM = (megabytes << 20) - MAC_BOARD_RAM;
    return true;
}

bool MACSetROM(const uint8_t *rom,uint32_t size) {
    if (size != MAC_ROM_SIZE) { LOG("A ROM of %d bytes ?",(int)size);return false; }
    uint32_t sum = 0;                                                               // Its words, after the first long, which is what they come to
    for (uint32_t i = 0;i < size;i += 2) {
        const uint16_t v = (rom[i] << 8) | rom[i + 1];
        *(uint16_t *)(mac.rom + i) = v;
        if (i >= 4) sum += v;
    }
    const uint32_t right = ((uint32_t)rom[0] << 24) | (rom[1] << 16) | (rom[2] << 8) | rom[3];
    if (sum != right) LOG("The ROM's checksum is wrong (%08X)",(unsigned)sum);
    if (right != 0x350EACF0) LOG("This isn't a Macintosh LC's ROM (%08X)",(unsigned)right);
    return true;
}

bool MACInitialise(void) {
    static const CPUMACHINE machine = { _Read,_Write,_ResetDevices,_Code };
    if (mac.rom == NULL) {
        mac.rom = _Allocate(MAC_ROM_SIZE);mac.vram = _Allocate(MAC_VRAM_SIZE);mac.ram = _Allocate(0x800000 + MAC_BOARD_RAM);
        if (mac.rom == NULL || mac.vram == NULL || mac.ram == NULL || !CPUInitialise(&machine,mac.ram,MAC_BOARD_RAM)) return false;
    }
    EGRInitialise(&mac.via,_EgretChanged);
    return true;
}

void MACReset(bool isCold) {
    if (isCold) {
        memset(mac.ram,0,0x800000 + MAC_BOARD_RAM);memset(mac.vram,0,MAC_VRAM_SIZE);
        mac.simmSize = wantedSIMM;mac.monitor = wantedMonitor;
    }
    mac.runsTo = 0;mac.overlay = true;mac.ramConfig = 0;
    memset(mac.pseudo,0,sizeof(mac.pseudo));mac.pseudo[2] = 0x7F;
    cpu.noBus = 0;
    viaDue = MAC_NEVER;
    VIAReset(&mac.via,VIATIME());
    VIASetPortInputs(&mac.via,VIA_PORT_A,0xD5,VIATIME());
    VIASetPortInputs(&mac.via,VIA_PORT_B,8,VIATIME());
    _ResetDevices();
    EGRReset(mac.cpuTime);
    CPUSetPages(0,256,NULL,NULL);
    for (int i = 0;i < 0x40;i += 8) CPUSetPages(i,8,mac.rom,NULL);
    CPUSetPages(0xF4,MAC_VRAM_SIZE >> 16,mac.vram,mac.vram);
    CPUShowChip(false);
    CPUSetCosts(2,1,1,1);
    CPUReset();
    MACLook();
}
