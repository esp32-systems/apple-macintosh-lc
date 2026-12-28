// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      floppy.c
//      Purpose :   Tests the floppy drive and its controller, by copying disks through them.
//      Date :      28th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      A disk of each kind is read a byte at a time, as the Mac does. That is all written to a blank one, whose image has to be the
//      same. The files are in memory. No ROM is needed.
//

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "storage_module.h"
#include "maclc_module.h"
#include "disk_module.h"

#define TRACK               (13000)

MACHINE mac;
static uint8_t file[2000000];                                                       // The one file, and what a name says of it
static uint32_t size,at;
static int failures = 0,checks = 0;
static int64_t now = 0;

int64_t MACTime(void) { return now += 1000; }
int32_t FSOpenMode(char *name,int mode) { at = 0;return (strcmp(name,"protected") == 0 && (mode & FSMODE_WRITE)) ? FSERR_PROTECTED : 1; }
int32_t FSClose(int32_t h) { return 0; }
int32_t FSSize(int32_t h) { return size; }
int32_t FSSync(int32_t h) { return 0; }
int32_t FSTruncate(int32_t h) { size = at;return 0; }
int32_t FSSeek(int32_t h,uint32_t p) { at = p;return 0; }
int32_t FSRead(int32_t h,void *d,uint32_t n) { if (at + n > size) n = (at < size) ? size - at : 0;memcpy(d,file + at,n);at += n;return n; }
int32_t FSWrite(int32_t h,void *d,uint32_t n) { memcpy(file + at,d,n);at += n;if (at > size) size = at;return n; }

static void _Check(const char *what,bool ok) { checks++;if (!ok) { failures++;printf("Wrong : %s\n",what); } }
static void _Side(int side) { mac.via.ddrA = 0x20;mac.via.orA = side ? 0x20 : 0; }

//
//      The IWM's lines are set by looking at an address : each has one to turn it off, and one to turn it on.
//
static void _Lines(int what) { for (int i = 0;i < 3;i++) SWMRead(i * 2 + ((what >> i) & 1)); }
static bool _Sense(int what) { _Side(what & 8);_Lines(what);SWMRead(13);const bool is = (SWMRead(14) & 0x80) != 0;SWMRead(12);return is; }
static void _Command(int what) { _Side(what & 8);_Lines(what);SWMRead(7);SWMRead(6); }

static void _ToISM(void) {
    SWMRead(8);SWMRead(13);
    SWMWrite(15,0x57);SWMWrite(15,0x17);SWMWrite(15,0x57);SWMWrite(15,0x57);
}

static void _Copy(const char *name,uint32_t bytes,bool isMFM) {
    static uint8_t before[2000000];
    static uint16_t tracks[160][TRACK];
    char what[80];
    const int sides = (bytes == 409600) ? 1 : 2;
    for (uint32_t i = 0;i < bytes;i++) file[i] = before[i] = rand() >> 7;
    size = bytes;
    SWMReset();
    snprintf(what,sizeof(what),"%s goes in",name);_Check(what,FLPInsert(name));
    SWMRead(9);SWMRead(10);
    snprintf(what,sizeof(what),"%s : a disk is there, and can be written",name);_Check(what,!_Sense(8) && _Sense(9));
    snprintf(what,sizeof(what),"%s : its hole",name);_Check(what,_Sense(15) == (bytes != 1474560));
    _Command(4);for (int i = 0;i < 80 && _Sense(10);i++) _Command(1);
    snprintf(what,sizeof(what),"%s : track 0 is found",name);_Check(what,!_Sense(10));
    _Command(isMFM ? 9 : 13);_Command(2);_Command(0);
    for (int pass = 0;pass < 2;pass++) {                                            // Read it, then write it on a blank
        if (pass == 1) { memset(file,0,sizeof(file));FLPInsert(name); }
        for (int t = 0;t < 80;t++) {
            for (int side = 0;side < sides;side++) {
                uint16_t *d = tracks[t * 2 + side];
                _Side(side);
                if (!isMFM && pass == 0) for (int i = 0;i < TRACK;i++) d[i] = SWMRead(12);
                if (!isMFM && pass == 1) { SWMRead(13);SWMWrite(15,d[0]);for (int i = 1;i < TRACK;i++) SWMWrite(13,d[i]);SWMRead(14);SWMRead(12); }
                if (isMFM) {                                                        // The other half of the chip
                    _ToISM();SWMWrite(7,0x82);
                    if (pass == 1) SWMWrite(7,0x10);
                    SWMWrite(7,8);
                    for (int i = 0;i < TRACK;i++) {
                        const uint8_t h = SWMRead(15);
                        if (pass == 1) { if (d[i] & FLP_GOOD) SWMWrite(2,0); else if (!(d[i] & 0x400)) SWMWrite((d[i] & FLP_MARK) ? 1 : 0,d[i]); }
                        else {
                            d[i] = ((h & 1) ? FLP_MARK : 0) | ((h & 2) ? 0 : FLP_GOOD);d[i] |= SWMRead(9);
                            if ((d[i] & FLP_GOOD) && i > 0) d[i - 1] |= 0x400;      // A CRC is written as one
                        }
                    }
                    SWMWrite(6,0x18);SWMWrite(6,0x40);
                    SWMRead(9);SWMRead(10);
                }
            }
            _Command(1);
        }
        if (pass == 0) { _Command(4);for (int i = 0;i < 80;i++) _Command(1);_Command(0); }
    }
    snprintf(what,sizeof(what),"%s : the copy is the same",name);_Check(what,size == bytes && memcmp(file,before,bytes) == 0);
    _Command(7);
    snprintf(what,sizeof(what),"%s : it comes out",name);_Check(what,!FLPIsThere() && _Sense(8));
}

//
//      One sector is written, as the Mac does it : after its address, and with a CRC of the chip's.
//
static uint8_t _Byte(void) { return SWMRead(9); }

static void _OneSector(void) {
    size = 1474560;for (uint32_t i = 0;i < size;i++) file[i] = i / DSK_BLOCK;
    FLPInsert("one");SWMReset();SWMRead(9);SWMRead(10);
    _Command(4);for (int i = 0;i < 80;i++) _Command(1);
    _Command(9);_Command(2);_Side(1);_ToISM();SWMWrite(7,0x82);
    int sector = 0;
    for (int i = 0;i < 40 && sector != 5;i++) {
        SWMWrite(6,0x18);SWMWrite(7,8);
        if (_Byte() != 0xA1 || _Byte() != 0xA1 || _Byte() != 0xA1 || _Byte() != 0xFE) continue;
        const int track = _Byte(),side = _Byte();
        sector = _Byte();_Byte();
        const int crc = _Byte() << 8,all = crc | _Byte();
        if (sector == 1) _Check("the CRC of track 0, side 1, sector 1",track == 0 && side == 1 && all == 0xFD5F);
    }
    SWMWrite(6,0x18);SWMWrite(7,0x10);SWMWrite(7,8);
    for (int i = 0;i < 12;i++) SWMWrite(0,0);
    for (int i = 0;i < 3;i++) SWMWrite(1,0xA1);
    SWMWrite(0,0xFB);
    for (int i = 0;i < DSK_BLOCK;i++) SWMWrite(0,0x77);
    SWMWrite(2,0);SWMWrite(0,0x4E);SWMWrite(6,0x18);
    bool ok = true;
    for (uint32_t i = 0;i < size;i++) if (file[i] != ((i / DSK_BLOCK == 18 + 4) ? 0x77 : (uint8_t)(i / DSK_BLOCK))) ok = false;
    _Check("one sector is written, and no other",ok);
}

int main(void) {
    _OneSector();
    _Copy("400K",409600,false);
    _Copy("800K",819200,false);
    _Copy("720K",737280,true);
    _Copy("1.44M",1474560,true);
    size = 819201;_Check("another size doesn't go in",!FLPInsert("odd"));
    size = 819200;FLPInsert("protected");
    SWMReset();SWMRead(9);SWMRead(10);_Check("a read only file is a protected disk",!_Sense(9));
    memset(file,0,sizeof(file));file[0x41] = 0x0C;file[0x42] = 0x80;file[0x52] = 1; // A DiskCopy 4.2 file's 819200
    size = 819200 + 84;_Check("DiskCopy 4.2",FLPInsert("copy") && !_Sense(9));
    printf("%d checks, %d wrong\n",checks,failures);
    return failures != 0;
}
