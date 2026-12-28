// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      adb.c
//      Purpose :   The Apple Desktop Bus : a keyboard and a mouse.
//      Date :      28th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************

#include <string.h>
#include "common_module.h"
#include "egret_module.h"
#include "usb_keycodes.h"

#define KEYBOARD            (2)                                                     // Where they are to begin with
#define MOUSE               (3)
#define QUEUE               (64)

static struct { uint8_t address,handler; } devices[2];                              // The keyboard, then the mouse
static uint8_t keys[QUEUE];
static uint32_t keysIn,keysOut;
static int32_t moveX,moveY;
static bool button,wasButton;
static uint16_t modifiers;                                                          // Register 2 : 0 is down

void ADBReset(void) {
    devices[0].address = KEYBOARD;devices[0].handler = 1;
    devices[1].address = MOUSE;devices[1].handler = 1;
    keysIn = keysOut = 0;moveX = moveY = 0;button = wasButton = false;modifiers = 0xFFFF;
}

void ADBKey(uint8_t code,bool isDown) {
    if (keysIn - keysOut < QUEUE) keys[keysIn++ % QUEUE] = code | (isDown ? 0 : 0x80);
}
void ADBMoveMouse(int dx,int dy) { moveX += dx;moveY += dy; }
void ADBSetButton(bool isDown) { button = isDown; }

static bool _HasNews(int n) { return n == 0 ? keysIn != keysOut : (moveX != 0 || moveY != 0 || button != wasButton); }
bool ADBHasNews(void) { return _HasNews(0) || _HasNews(1); }

static int _Clip(int32_t *v) {
    const int n = (*v > 63) ? 63 : (*v < -64) ? -64 : *v;
    *v -= n;
    return n & 0x7F;
}

static int _Register0(int n,uint8_t *reply) {
    if (!_HasNews(n)) return -1;
    if (n == 0) {
        reply[0] = keys[keysOut++ % QUEUE];
        reply[1] = (keysIn != keysOut) ? keys[keysOut++ % QUEUE] : 0xFF;
    } else {
        reply[0] = (button ? 0 : 0x80) | _Clip(&moveY);
        reply[1] = 0x80 | _Clip(&moveX);
        wasButton = button;
    }
    return 2;
}

int ADBPoll(uint8_t *reply,uint8_t *command) {
    const int n = _HasNews(1) ? 1 : 0;
    *command = (devices[n].address << 4) | 0x0C;
    return _Register0(n,reply);
}

int ADBCommand(const uint8_t *packet,int size,uint8_t *reply) {
    const int address = packet[0] >> 4,action = (packet[0] >> 2) & 3,reg = packet[0] & 3;
    if (action == 0) {                                                              // Reset, or flush
        if (reg == 0) ADBReset();
        return 0;
    }
    bool wasHeard = false;
    for (int n = 0;n < 2;n++) {
        if (devices[n].address != address) continue;
        wasHeard = true;
        if (action == 3) {                                                          // Talk
            if (reg == 0) return _Register0(n,reply);
            if (reg == 2 && n == 0) { reply[0] = modifiers >> 8;reply[1] = modifiers;return 2; }
            if (reg == 3) { reply[0] = 0x20 | devices[n].address;reply[1] = devices[n].handler;return 2; }
            return -1;
        }
        if (action == 2 && reg == 3 && size >= 3) {                                 // Listen : move it, or be another kind
            const uint8_t handler = packet[2];
            if (handler == 0 || handler == 0xFE) devices[n].address = packet[1] & 15;
            else if (handler <= 3) devices[n].handler = (n == 1 && handler > 2) ? devices[n].handler : handler;
            return 0;
        }
    }
    return (action == 2 && wasHeard) ? 0 : (action == 3) ? -1 : 0;
}

//
//      USB's keys as ADB's. $FF : none.
//
static const uint8_t fromUSB[0x68] = {
    0xFF,0xFF,0xFF,0xFF,0x00,0x0B,0x08,0x02,0x0E,0x03,0x05,0x04,0x22,0x26,0x28,0x25,// -, A to L
    0x2E,0x2D,0x1F,0x23,0x0C,0x0F,0x01,0x11,0x20,0x09,0x0D,0x07,0x10,0x06,0x12,0x13,// M to Z, 1, 2
    0x14,0x15,0x17,0x16,0x1A,0x1C,0x19,0x1D,0x24,0x35,0x33,0x30,0x31,0x1B,0x18,0x21,// 3 to 0, Return, Escape, Delete, Tab, Space, - = [
    0x1E,0x2A,0x2A,0x29,0x27,0x32,0x2B,0x2F,0x2C,0x39,0x7A,0x78,0x63,0x76,0x60,0x61,// ] \ # ; ' ` , . / Caps, F1 to F6
    0x62,0x64,0x65,0x6D,0x67,0x6F,0x69,0x6B,0x71,0x72,0x73,0x74,0x75,0x77,0x79,0x3C,// F7 to F12, F13 to F15, Help, Home, PgUp, Del, End, PgDn, right
    0x3B,0x3D,0x3E,0x47,0x4B,0x43,0x4E,0x45,0x4C,0x53,0x54,0x55,0x56,0x57,0x58,0x59,// left, down, up, the keypad
    0x5B,0x5C,0x52,0x41,0x0A,0xFF,0xFF,0x51
};
static const uint8_t fromModifier[8] = { 0x36,0x38,0x3A,0x37,0x36,0x38,0x3A,0x37 }; // Control, Shift, Option, Command

void ADBKeyUSB(uint8_t usbCode,bool isDown) {
    const uint8_t code = (usbCode >= 0xE0 && usbCode < 0xE8) ? fromModifier[usbCode - 0xE0] : (usbCode < sizeof(fromUSB)) ? fromUSB[usbCode] : 0xFF;
    static const uint8_t bits[] = { 0x36,3,0x38,2,0x3A,1,0x37,0,0x39,5 };           // In register 2's first byte
    if (code == 0xFF) return;
    for (int i = 0;i < 10;i += 2) if (bits[i] == code) modifiers = isDown ? modifiers & ~(0x100 << bits[i + 1]) : modifiers | (0x100 << bits[i + 1]);
    ADBKey(code,isDown);
}

//
//      Typing : a key every few frames.
//
static char typing[1024];
static int typeAt = 0,typeWait = 0;
void ADBType(const char *text) { snprintf(typing,sizeof(typing),"%s",text);typeAt = 0; }

void ADBFrame(void) {
    static const char plain[] = "abcdefghijklmnopqrstuvwxyz1234567890\n\033\b\t -=[]\\#;'`,./",shifted[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZ!@#$%^&*()\001\001\001\001\001_+{}|~:\"~<>?";
    static uint8_t held = 0;
    static bool isShifted = false;
    if (typeWait > 0 && --typeWait > 0) return;
    if (held != 0) { ADBKeyUSB(held,false);if (isShifted) ADBKeyUSB(0xE1,false);held = 0;typeWait = 3;return; }
    const char c = typing[typeAt];
    if (c == '\0') return;
    typeAt++;
    const char *p = strchr(plain,c);
    isShifted = p == NULL;
    if (isShifted && (p = strchr(shifted,c)) == NULL) return;
    held = 4 + (p - (isShifted ? shifted : plain));
    if (isShifted) ADBKeyUSB(0xE1,true);
    ADBKeyUSB(held,true);
    typeWait = 3;
}
