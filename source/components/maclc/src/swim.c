// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      swim.c
//      Purpose :   The floppy controller, a SWIM : two chips in one.
//      Date :      28th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      It starts as an IWM, which is for Apple's own 400K and 800K disks. Writing four modes one after another, with bit 6 as
//      1, 0, 1, 1, makes it the other (the ISM), which is for MFM ones. Clearing bit 6 of that one's mode goes back.
//
//      There is always a byte ready, and always room for one : the disk goes round as fast as the Mac wants it to.
//

#include "maclc_module.h"
#include "disk_module.h"

#define ENABLE              (0x10)                                                  // The IWM's lines, after 4 for the drive
#define SECOND              (0x20)
#define Q6                  (0x40)
#define Q7                  (0x80)

#define M_CLEAR             (0x01)                                                  // The ISM's mode
#define M_ACTION            (0x08)
#define M_WRITE             (0x10)
#define M_ISM               (0x40)
#define M_MOTOR             (0x80)

static uint8_t lines,iwmMode,switching;                                             // CA0-2, LSTRB, motor, drive, Q6, Q7
static bool isISM;
static uint8_t mode,phases,setup,error,parameters[16],parameter;
static bool isFound;                                                                // It is reading, and has got to a mark

void SWMReset(void) {
    FLPEndWrite();
    lines = iwmMode = switching = mode = phases = setup = error = parameter = 0;
    isISM = isFound = false;
}

static int _Side(void) { return (mac.via.orA & mac.via.ddrA & 0x20) ? 1 : 0; }
static bool _IsOurs(void) { return isISM ? (mode & 0x86) == 0x82 : (lines & (ENABLE | SECOND)) == ENABLE; } // The drive inside, not another
static bool _Sense(void) { return !_IsOurs() || FLPSense(((isISM ? phases : lines) & 7) | (_Side() << 3)); }

static void _Phases(uint8_t was,uint8_t is) {                                       // LSTRB going up does what the others say
    if (_IsOurs() && !(was & 8) && (is & 8)) FLPCommand((is & 7) | (_Side() << 3));
}

// *******************************************************************************************
//
//                                              IWM
//
// *******************************************************************************************

static void _Line(int reg) {
    const uint8_t was = lines;
    if (reg & 1) lines |= 1 << (reg >> 1); else lines &= ~(1 << (reg >> 1));
    _Phases(was,lines);
    if ((lines & (Q7 | ENABLE)) != (Q7 | ENABLE)) FLPEndWrite();
}

static uint8_t _ReadIWM(int reg) {
    _Line(reg);
    switch (lines & (Q6 | Q7)) {
        case 0  : {
            const int d = _IsOurs() ? FLPPeek(_Side()) : -1;
            if (d < 0) return 0xFF;
            FLPNext();
            return d | 0x80;                                                        // A byte has come when its top bit has
        }
        case Q6 : return (_Sense() ? 0x80 : 0) | (iwmMode & 0x1F) | ((lines & ENABLE) ? 0x20 : 0);
        case Q7 : return 0xFF;                                                      // Ready, and hasn't run out
        default : return 0xFF;
    }
}

static void _WriteIWM(int reg,uint8_t d) {
    _Line(reg);
    if ((lines & (Q6 | Q7)) != (Q6 | Q7) || !(reg & 1)) return;
    if (lines & ENABLE) { if (_IsOurs()) FLPWrite(_Side(),d);return; }
    iwmMode = d;
    switching = ((switching << 1) | ((d >> 6) & 1)) & 15;
    if (switching == 0x0B) { switching = 0;isISM = true;mode = M_ISM; }
}

// *******************************************************************************************
//
//                                              ISM
//
// *******************************************************************************************

static int _Next(void) {                                                            // What it would read, or -1
    if ((mode & (M_ACTION | M_WRITE)) != M_ACTION || !_IsOurs()) return -1;
    if (!isFound) isFound = FLPFindMark(_Side());
    return isFound ? FLPPeek(_Side()) : -1;
}

static uint8_t _ReadData(bool isMark) {
    const int d = _Next();
    if (d < 0) { if ((mode & M_ACTION) && error == 0) error = 4;return 0xFF; }
    if (!isMark && (d & FLP_MARK) && error == 0) error = 2;
    FLPNext();
    return d;
}

static uint8_t _Handshake(void) {
    uint8_t h = 0x04 | (_Sense() ? 0x08 : 0) | (error ? 0x20 : 0);
    if (mode & M_WRITE) return h | 0xC0;
    const int d = _Next();
    if (d >= 0) h |= 0xC0 | ((d & FLP_MARK) ? 1 : 0) | ((d & FLP_GOOD) ? 0 : 2);
    return h;
}

static uint8_t _ReadISM(int reg) {
    switch (reg & 7) {
        case 0  : return _ReadData(false);
        case 1  : return _ReadData(true);
        case 2  : { const uint8_t e = error;error = 0;return e; }
        case 3  : { const uint8_t p = parameters[parameter];parameter = (parameter + 1) & 15;return p; }
        case 4  : return phases;
        case 5  : return setup;
        case 6  : return mode;
        default : return _Handshake();
    }
}

static void _SetMode(uint8_t is) {
    const uint8_t was = mode;
    mode = is;
    if ((is & (M_ACTION | M_WRITE)) != (M_ACTION | M_WRITE)) FLPEndWrite();
    if (!(is & M_ACTION) || !(was & M_ACTION)) isFound = false;
    if (!(is & M_ISM)) isISM = false;
}

static void _WriteISM(int reg,uint8_t d) {
    if (reg & 8) return;
    switch (reg) {
        case 0 : case 1 : case 2 :                                                  // (Two are given before it starts, but only zeros)
            if ((mode & (M_ACTION | M_WRITE)) == (M_ACTION | M_WRITE) && _IsOurs()) FLPWrite(_Side(),(reg == 2) ? FLP_GOOD : (reg == 1) ? d | FLP_MARK : d);
            break;
        case 3 : parameters[parameter] = d;parameter = (parameter + 1) & 15;break;
        case 4 : { const uint8_t was = phases;phases = d;_Phases(was,d);break; }
        case 5 : setup = d;break;
        case 6 : parameter = 0;_SetMode(mode & ~d);break;
        case 7 : _SetMode(mode | d);break;
    }
}

uint8_t SWMRead(int reg) { return isISM ? _ReadISM(reg) : _ReadIWM(reg); }
void SWMWrite(int reg,uint8_t d) { if (isISM) _WriteISM(reg,d); else _WriteIWM(reg,d); }
