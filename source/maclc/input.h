// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      input.h
//      Purpose :   What the keyboard and mouse do.
//      Date :      28th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
#pragma once
#include "common_module.h"

void INPInitialise(void);
void INPKey(uint8_t code,uint8_t modifiers,bool isDown);                            // As if one on the keyboard had
void INPUpdate(void);                                                               // Between frames
