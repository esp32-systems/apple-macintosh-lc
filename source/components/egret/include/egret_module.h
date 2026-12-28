// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      egret_module.h
//      Purpose :   The Egret : ADB, the clock, the settings memory (PRAM) and reset.
//      Date :      28th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************

#pragma once
#include <stdint.h>
#include <stdbool.h>
#include "via_module.h"

#define EGR_PRAM_SIZE       (256)
#define EGR_NEVER           (INT64_MAX)

//
//      Times are in CPU cycles.
//
void EGRInitialise(VIA *via,void (*changed)(void));                                 // changed : it has something to do sooner, or a line has moved
void EGRReset(int64_t now);
void EGRSetTime(uint32_t seconds);                                                  // From 1904, local
void EGRPortB(uint8_t value,int64_t now);                                           // The Mac has written port B
bool EGRIsAsking(void);                                                             // Port B, bit 3 is 0
int64_t EGRNext(void);                                                              // When it next does something
void EGRRun(int64_t now,uint64_t viaTime);                                          // Do it
void EGRPoll(int64_t now);                                                          // Has the keyboard or mouse something new ? Often
void EGRSecond(int64_t now);                                                        // Once a second
uint8_t *EGRGetPRAM(void);
bool EGRWantsReset(void);                                                           // The Mac has asked for a restart (once)

//
//      The ADB : a keyboard and a mouse.
//
void ADBReset(void);
int ADBCommand(const uint8_t *packet,int size,uint8_t *reply);                      // How much is replied, or -1 : nobody answered
int ADBPoll(uint8_t *reply,uint8_t *command);                                       // If a device has something new
bool ADBHasNews(void);
void ADBKey(uint8_t code,bool isDown);                                              // An ADB key code
void ADBKeyUSB(uint8_t usbCode,bool isDown);
void ADBMoveMouse(int dx,int dy);
void ADBSetButton(bool isDown);
void ADBType(const char *text);                                                     // Then ADBFrame() presses the keys
void ADBFrame(void);
