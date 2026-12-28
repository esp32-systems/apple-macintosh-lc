// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      scsi.c
//      Purpose :   SCSI : a 5380, with nothing on the bus yet.
//      Date :      28th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************

#include "maclc_module.h"

static uint8_t regs[8];

void SCSReset(void) { memset(regs,0,sizeof(regs)); }

uint8_t SCSRead(int reg) {
    switch (reg) {
        case 0  : return (regs[1] & 1) ? regs[0] : 0;
        case 1  : return regs[1] & 0x9F;
        case 4  : return ((regs[1] & 0x80) ? 0x80 : 0) | ((regs[1] & 8) ? 0x40 : 0) | ((regs[1] & 4) ? 2 : 0);
        case 5  : return 8;
        case 6  : return 0;
        case 7  : return 0;
        default : return regs[reg];
    }
}
void SCSWrite(int reg,uint8_t d) { regs[reg] = d; }
uint8_t SCSReadDMA(void) { return 0; }
void SCSWriteDMA(uint8_t d) { }
