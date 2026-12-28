// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      scc.c
//      Purpose :   The serial ports : an 8530 with nothing on the end of either.
//      Date :      28th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************

#include "maclc_module.h"

static uint8_t written[2][16],pointer[2];

void SCCReset(void) { memset(written,0,sizeof(written));pointer[0] = pointer[1] = 0; }

uint8_t SCCRead(int reg) {
    if (reg & 2) return 0;
    const int n = pointer[reg];
    pointer[reg] = 0;
    switch (n) {
        case 0  : case 4 : return 0x44;                                             // Ready to send
        case 1  : case 5 : return 0x07;                                             // All sent
        case 2  : return written[0][2];                                             // (Shared)
        case 12 : return written[reg][12];
        case 13 : return written[reg][13];
        case 15 : return written[reg][15] & 0xFA;
        default : return 0;
    }
}

void SCCWrite(int reg,uint8_t d) {
    if (reg & 2) return;
    const int n = pointer[reg];
    if (n == 0) { pointer[reg] = (d & 7) | (((d & 0x38) == 8) ? 8 : 0);return; }
    pointer[reg] = 0;
    if (n == 2 || n == 9) written[0][n] = d; else written[reg][n] = d;
}
