// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      maclc_module.h
//      Purpose :   The Macintosh LC : the V8 and what is round it.
//      Date :      28th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************

#pragma once
#include "common_module.h"
#include "cpu_module.h"
#include "via_module.h"

#define MAC_CLOCK           (15667200)
#define MAC_FRAME           (260469)                                                // CPU cycles in one of its 60.15Hz ticks
#define MAC_VIA_CYCLES      (20)
#define MAC_ROM_SIZE        (0x80000)
#define MAC_BOARD_RAM       (0x200000)
#define MAC_VRAM_SIZE       (0x80000)
#define MAC_NEVER           (INT64_MAX)
#define MAC_SOUND_CYCLES    (704)                                                   // CPU cycles in one of its samples : 22254.5Hz

typedef struct {
    uint8_t *ram,*rom,*vram;                                                        // Words in the host's order. The SIMMs, then the board's
    uint32_t simmSize;                                                              // 0, 2M, 4M or 8M
    int64_t cpuTime;                                                                // In CPU cycles : before the run it is in
    int64_t runsTo;                                                                 // The CPU is running, up to here (or 0)
    uint32_t frames;
    bool overlay;                                                                   // The ROM is at 0
    uint8_t ramConfig,pseudo[32];                                                   // The pseudo-VIA's registers
    int monitor;                                                                    // 2 : 512 x 384, 6 : 640 x 480
    uint32_t palette[256];
    bool isSCSI;
    VIA via;
} MACHINE;

extern MACHINE mac;

typedef struct {
    uint32_t frames,drawn;
    uint64_t busy;                                                                  // Microseconds spent running it
} MACSTATISTICS;
#define MAC_MAX_SPEED       (16)
bool MACUpdate(void);                                                               // Run a frame, if it is time
void MACSetSpeed(int times);                                                        // 0 flat out
int MACGetSpeed(void);
void MACSetTurbo(int times);                                                        // The CPU's speed only, 1 to 8
int MACGetTurbo(void);
int MACTurboNow(void);                                                              // Less than that if there isn't time for it
void MACPause(bool on);
bool MACIsPaused(void);
void MACRunFrames(uint32_t frames);
uint32_t MACFramesLeft(void);
void MACDrawNextFrame(void);
MACSTATISTICS *MACGetStatistics(void);

bool VIDInitialise(void);
void VIDDraw(void);
void VIDDrawAll(void);                                                              // The next has all of it
bool VIDReady(void);

bool MACInitialise(void);
bool MACSetROM(const uint8_t *rom,uint32_t size);
bool MACSetRAM(int megabytes);                                                      // 2, 4, 6 or 10. From the next cold reset
int MACGetRAM(void);
void MACSetMonitor(int which);                                                      // 2 : 512 x 384, 6 : 640 x 480. From the next cold reset
int MACGetMonitor(void);
void MACReset(bool isCold);
void MACRunFrame(void);
int64_t MACTime(void);                                                              // In CPU cycles, even while it runs
void MACLook(void);                                                                 // Something is due sooner, or an interrupt has changed
void MACSetLine(uint8_t mask,bool on);                                              // The pseudo-VIA's flags : 8 SCSI, 1 its DRQ, $10 sound

void MACCopyTo(uint32_t a,const uint8_t *from,int size);                            // The Mac's memory
void MACCopyFrom(uint8_t *to,uint32_t a,int size);

int MACWidth(void);
int MACHeight(void);
void MACDrawLine(int y,uint8_t *bgr);                                               // MACWidth() pixels

//
//      The chips.
//
void ASCReset(void);
uint32_t ASCRead(uint32_t a);
void ASCWrite(uint32_t a,uint8_t d);
void ASCRun(int64_t now);
int64_t ASCNext(void);
void ASCFill(int16_t *stereo,int frames,int rate);                                  // From the sound task

void SCCReset(void);
uint8_t SCCRead(int reg);                                                           // 0 B's control, 1 A's, 2 B's data, 3 A's
void SCCWrite(int reg,uint8_t d);

void SWMReset(void);
uint8_t SWMRead(int reg);
void SWMWrite(int reg,uint8_t d);
