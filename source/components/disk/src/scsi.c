// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      scsi.c
//      Purpose :   SCSI : the Mac's 5380, and the disks as they are on the bus.
//      Date :      28th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************

#include "maclc_module.h"
#include "disk_module.h"

typedef enum { FREE,SELECTED,COMMAND,DATA_IN,DATA_OUT,STATUS,MESSAGE } PHASE;       // SELECTED : a disk has said so

#define ICR_RST             (0x80)                                                  // Initiator command
#define ICR_ACK             (0x10)
#define ICR_BSY             (0x08)
#define ICR_SEL             (0x04)
#define ICR_ATN             (0x02)
#define ICR_DATA            (0x01)
#define MODE_ARBITRATE      (0x01)
#define MODE_DMA            (0x02)
#define READ_BLOCKS         (32)

static uint8_t data,icr,mode,tcr;
static PHASE phase;
static bool isAsking,isTold,isStarted;                                              // REQ ; an interrupt ; DMA
static int target;
static uint8_t command[12],status,sense,*bytes,buffer[READ_BLOCKS * DSK_BLOCK];
static int at,count,commandSize;
static uint32_t block,blocksLeft;                                                   // After what is in the buffer

static int _Phase(void) { static const uint8_t lines[] = { 0,0,2,1,0,3,7 };return lines[phase]; } // MSG, C/D, I/O
static bool _Matches(void) { return (tcr & 7) == _Phase(); }
static bool _IsReady(void) { return isAsking && (mode & MODE_DMA) && isStarted && _Matches() && phase >= COMMAND; }

static void _Lines(void) {
    if (isAsking && (mode & MODE_DMA) && isStarted && !_Matches()) isTold = true;
    MACSetLine(8,isTold);MACSetLine(1,_IsReady());
}

static void _Go(PHASE to,uint8_t *from,int size) { phase = to;bytes = from;at = 0;count = size;isAsking = to != FREE; }
static void _End(uint8_t result) { static uint8_t s;s = status = result;_Go(STATUS,&s,1); }
static void _Refuse(uint8_t why) { sense = why;_End(2); }
static void _Give(int size,int wanted) { if (wanted < size) size = wanted;if (size == 0) _End(0); else { blocksLeft = 0;_Go(DATA_IN,buffer,size); } }

static void _ReadMore(void) {
    const int n = (blocksLeft > READ_BLOCKS) ? READ_BLOCKS : blocksLeft;
    if (!DSKRead(target,block,n,buffer)) { _Refuse(3);return; }
    block += n;blocksLeft -= n;
    _Go(DATA_IN,buffer,n * DSK_BLOCK);
}
static void _WriteMore(void) { _Go(DATA_OUT,buffer,((blocksLeft > READ_BLOCKS) ? READ_BLOCKS : blocksLeft) * DSK_BLOCK); }

static void _Obey(void) {
    const uint8_t op = command[0];
    block = (commandSize == 6) ? ((command[1] & 31) << 16) | (command[2] << 8) | command[3] : ((uint32_t)command[2] << 24) | (command[3] << 16) | (command[4] << 8) | command[5];
    blocksLeft = (commandSize == 6) ? (command[4] == 0 ? 256 : command[4]) : (command[7] << 8) | command[8];
    const uint32_t all = DSKBlocks(target);
    const int wanted = (commandSize == 6) ? command[4] : blocksLeft;
    memset(buffer,0,64);
    switch (op) {
        case 0x00 : case 0x01 : case 0x04 : case 0x1B : case 0x1E : case 0x2F : case 0x35 : _End(0);break;
        case 0x03 : buffer[0] = 0x70;buffer[2] = sense;buffer[7] = 10;sense = 0;_Give(18,wanted == 0 ? 4 : wanted);break;
        case 0x08 : case 0x28 : if (block + blocksLeft > all) _Refuse(5); else if (blocksLeft == 0) _End(0); else _ReadMore();break;
        case 0x0A : case 0x2A : if (block + blocksLeft > all) _Refuse(5); else if (blocksLeft == 0) _End(0); else _WriteMore();break;
        case 0x12 :
            memcpy(buffer,"\0\0\1\1\37\0\0\0 EMULATEDDISK            1.0 ",36);
            _Give(36,wanted);
            break;
        case 0x15 : if (wanted == 0) _End(0); else { blocksLeft = 0;_Go(DATA_OUT,buffer,wanted); }break;
        case 0x1A :
            buffer[0] = 11;buffer[3] = 8;buffer[5] = all >> 16;buffer[6] = all >> 8;buffer[7] = all;buffer[10] = DSK_BLOCK >> 8;
            _Give(12,wanted);
            break;
        case 0x25 :
            for (int i = 0;i < 4;i++) buffer[i] = (all - 1) >> (24 - i * 8);
            buffer[6] = DSK_BLOCK >> 8;
            _Give(8,8);
            break;
        default   : LOG("SCSI : command %02X",op);_Refuse(5);break;
    }
}

static void _Next(void) {                                                           // That byte is done with
    isAsking = true;
    if (++at < count) return;
    switch (phase) {
        case COMMAND :
            if (at == 1) { count = commandSize = (command[0] < 0x20) ? 6 : (command[0] < 0x60) ? 10 : 12;break; }
            _Obey();
            break;
        case DATA_IN : if (blocksLeft != 0) _ReadMore(); else _End(0);break;
        case DATA_OUT :
            if (command[0] == 0x15) { _End(0);break; }
            if (!DSKWrite(target,block,count / DSK_BLOCK,buffer)) { _Refuse(7);break; }
            block += count / DSK_BLOCK;blocksLeft -= count / DSK_BLOCK;
            if (blocksLeft != 0) _WriteMore(); else _End(0);
            break;
        case STATUS : { static uint8_t done = 0;_Go(MESSAGE,&done,1);break; }
        default : _Go(FREE,NULL,0);break;
    }
}

static bool _IsIn(void) { return phase == DATA_IN || phase == STATUS || phase == MESSAGE; }

void SCSReset(void) { data = icr = mode = tcr = 0;isTold = isStarted = false;sense = 0;_Go(FREE,NULL,0);_Lines(); }

uint8_t SCSRead(int reg) {
    const uint8_t now = _IsIn() && at < count ? bytes[at] : (icr & ICR_DATA) ? data : 0;
    switch (reg) {
        case 0  : return now;
        case 1  : return (icr & 0x9F) | (((mode & MODE_ARBITRATE) && phase == FREE) ? 0x40 : 0);
        case 2  : return mode;
        case 3  : return tcr;
        case 4  : return ((icr & ICR_RST) ? 0x80 : 0) | ((phase != FREE || (icr & ICR_BSY)) ? 0x40 : 0) | (isAsking && phase >= COMMAND ? 0x20 : 0) |
                         (_Phase() << 2) | ((icr & ICR_SEL) ? 2 : 0);
        case 5  : return (_IsReady() ? 0x40 : 0) | (isTold ? 0x10 : 0) | (_Matches() ? 8 : 0) | ((icr & ICR_ATN) ? 2 : 0) | ((icr & ICR_ACK) ? 1 : 0);
        case 6  : return now;
        default : isTold = false;_Lines();return 0;
    }
}

void SCSWrite(int reg,uint8_t d) {
    const uint8_t was = icr;
    switch (reg) {
        case 0  : data = d;break;
        case 1  :
            icr = d;
            if (d & ICR_RST) { _Go(FREE,NULL,0);mode = tcr = 0;isStarted = false;isTold = true; }
            if (phase >= COMMAND) {
                if ((d & ~was) & ICR_ACK) { if (!_IsIn() && at < count) bytes[at] = data;isAsking = false; }
                if ((was & ~d) & ICR_ACK) _Next();
            }
            break;
        case 2  : mode = d;if (!(d & MODE_DMA)) isStarted = false;break;
        case 3  : tcr = d;break;
        case 5  : case 6 : case 7 : isStarted = true;break;
        default : break;
    }
    if (phase == FREE && (icr & (ICR_SEL | ICR_DATA | ICR_BSY)) == (ICR_SEL | ICR_DATA)) { // Which disk does it want ?
        for (int i = 0;i < DSK_DISKS;i++) if ((data & (1 << i)) && DSKIsThere(i)) { target = i;phase = SELECTED; }
    } else if (phase == SELECTED && !(icr & ICR_SEL)) _Go(COMMAND,command,1);
    _Lines();
}

uint8_t SCSReadDMA(void) {
    if (!_IsReady() || !_IsIn()) { _Lines();return 0; }
    const uint8_t v = bytes[at];
    _Next();_Lines();
    return v;
}
void SCSWriteDMA(uint8_t d) {
    if (!_IsReady() || _IsIn()) { _Lines();return; }
    bytes[at] = d;
    _Next();_Lines();
}
