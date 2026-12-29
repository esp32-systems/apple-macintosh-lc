// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      input.c
//      Purpose :   What the keyboard and mouse do.
//      Date :      28th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      Every key goes to the Mac, but for these :
//
//      Ctrl-Escape     Restart
//      Ctrl-F12        The processor's turbo, on or off
//      F12             The menu (and so does Print Screen)
//
//      Windows is Command, Alt is Option, and Menu is Command too. The wheel is the up and down arrows.
//

#include "macintosh.h"
#include "maclc_module.h"
#include "egret_module.h"
#include "usb_keycodes.h"
#include "input.h"
#include "menu.h"
#ifdef CPU_DEBUGGER
#include "cpu_debugger.h"
#endif

static volatile bool resetWanted = false,turboWanted = false;
static volatile uint16_t keys[64];                                                  // From the keyboard's task to the Mac's
static volatile uint32_t keysIn = 0,keysOut = 0;

/**
 * @brief      A key has gone down or up. (This is in the keyboard's task.)
 */
static void _KeyChanged(uint8_t code,uint8_t modifiers,bool isDown) {
    #ifdef CPU_DEBUGGER
    if (isDown && DBGIsShowing()) { DBGKeyPressed(code);return; }                   // They are the debugger's.
    #endif
    const bool ctrl = (modifiers & 0x11) != 0;
    if (isDown && code == KEY_ESC && ctrl) { resetWanted = true;return; }
    if (isDown && code == KEY_F12 && ctrl) { turboWanted = true;return; }
    if (isDown && MENKey(code)) return;
    #ifdef CPU_DEBUGGER
    if (isDown) DBGKeyPressed(code);
    #endif
    if (code == KEY_COMPOSE) code = KEY_LEFTMETA;
    if (keysIn - keysOut < 64) { keys[keysIn & 63] = code | (isDown ? 0x100 : 0);__sync_synchronize();keysIn++; }
}

void INPInitialise(void) { KBDSetKeyHandler(_KeyChanged); }
void INPKey(uint8_t code,uint8_t modifiers,bool isDown) { _KeyChanged(code,modifiers,isDown); }

void INPUpdate(void) {
    static int32_t lastX,lastY,lastButtons = 0;
    static bool wasMouse = false;
    while (keysOut != keysIn) { const uint16_t k = keys[keysOut & 63];keysOut++;ADBKeyUSB(k & 0xFF,(k & 0x100) != 0); }
    int32_t x,y,buttons;
    if (HIDGetMouseMovement(&x,&y)) {                                               // How far, since it started
        if (wasMouse && (x != lastX || y != lastY)) ADBMoveMouse(x - lastX,y - lastY);
        lastX = x;lastY = y;wasMouse = true;
        HIDGetMouseStatus(NULL,NULL,&buttons);
        if (buttons != lastButtons) { lastButtons = buttons;ADBSetButton(buttons != 0); } // A Mac's has one button : any is it
    }
    if (turboWanted) { turboWanted = false;MACSetTurbo((MACGetTurbo() == 1) ? 4 : 1); }
    if (resetWanted) { resetWanted = false;MACReset(false); }
}
