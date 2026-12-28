// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      menu.h
//      Purpose :   The menu and the settings.
//      Date :      28th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
#pragma once
#include <stdint.h>
#include <stdbool.h>

bool MENKey(uint8_t code);                                                          // One has gone down : true if it is the menu's
bool MENUpdate(void);                                                               // Call it all the time : true if it is open
void SETLoad(void);                                                                 // Before the command line's options
bool SETSave(void);
int SETGetVolume(void);
void SETSetVolume(int percent);
void PRMLoad(void);                                                                 // The Mac's settings memory, in a file
void PRMUpdate(void);                                                               // Save it, if it has changed. Once a frame
