// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      swim.c
//      Purpose :   The floppy controller, with no drive on it yet.
//      Date :      28th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************

#include "maclc_module.h"

static uint8_t lines,mode;                                                          // CA0-2, LSTRB, motor, drive, L6, L7

void SWMReset(void) { lines = mode = 0; }

static void _Line(int reg) { if (reg & 1) lines |= 1 << (reg >> 1); else lines &= ~(1 << (reg >> 1)); }

uint8_t SWMRead(int reg) {
    _Line(reg);
    switch (lines >> 6) {
        case 1  : return 0x80 | (mode & 0x1F) | ((lines & 0x10) ? 0x20 : 0);        // Sense is 1 : no drive
        case 2  : return 0xC0;
        default : return 0xFF;
    }
}

void SWMWrite(int reg,uint8_t d) {
    _Line(reg);
    if ((lines >> 6) == 3 && !(lines & 0x10)) mode = d;
}
