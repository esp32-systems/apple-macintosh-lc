// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      disk_module.h
//      Purpose :   Disks : image files, the SCSI bus hard ones are on, and the floppy drive.
//      Date :      28th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************

#pragma once
#include <stdint.h>
#include <stdbool.h>

#define DSK_DISKS           (7)                                                     // SCSI 0 to 6. The Mac itself is 7
#define DSK_BLOCK           (512)

//
//      An image is of a whole disk, with its partitions and a driver, or of a volume by itself. For one of those the emulator adds
//      the rest, before it.
//
bool DSKInsert(int disk,const char *name);                                          // NULL or "" : none
const char *DSKGetName(int disk);                                                   // "" : none
bool DSKIsThere(int disk);
uint32_t DSKBlocks(int disk);                                                       // As the Mac sees it
bool DSKRead(int disk,uint32_t block,int count,uint8_t *data);
bool DSKWrite(int disk,uint32_t block,int count,const uint8_t *data);
bool DSKIsBusy(void);                                                               // Used since this was last asked
void DSKFlush(void);

uint8_t DSKReadPort(int reg);                                                       // The Mac's driver
void DSKWritePort(int reg,uint8_t d);

//
//      The floppy drive. An image is 400K, 800K, 720K or 1.44M, or a DiskCopy 4.2 file of one (which can't be written).
//
#define FLP_MARK            (0x100)                                                 // With a byte : it is an MFM mark
#define FLP_GOOD            (0x200)                                                 // It ends a CRC that is right, or is where to write one
bool FLPInsert(const char *name);                                                   // NULL or "" : take it out
const char *FLPGetName(void);                                                       // "" : none
bool FLPIsThere(void);
bool FLPIsBusy(void);                                                               // Used since this was last asked
void FLPFlush(void);

bool FLPSense(int what);                                                            // For its controller
void FLPCommand(int what);
int FLPPeek(int side);                                                              // What is under the head, or -1
void FLPNext(void);
bool FLPFindMark(int side);
void FLPWrite(int side,int d);
void FLPEndWrite(void);

void SCSReset(void);
uint8_t SCSRead(int reg);
void SCSWrite(int reg,uint8_t d);
uint8_t SCSReadDMA(void);
void SCSWriteDMA(uint8_t d);
