// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      run.c
//      Purpose :   Running it against the clock.
//      Date :      28th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************

#include "maclc_module.h"
#include "disk_module.h"
#include "storage_module.h"
#ifdef CPU_DEBUGGER
#include "cpu_debugger.h"
#endif

#define SEEN_US         (16000)                                                     // Faster than real : drawn this often,
#define LATE_US         (40000)                                                     // and when late, this often

static int speed = 1;
static bool paused = false,drawNext = false;
static uint32_t framesLeft = 0;                                                     // Paused, but run these first
static uint64_t startTime = 0,framesSince = 0;                                      // The next is due at the start + these
static MACSTATISTICS statistics;
static int turbo = 1;

static void _StartAgain(void) { startTime = COMClockMicroseconds();framesSince = 0; }

void MACSetSpeed(int times) {
    speed = (times < 0) ? 0 : (times > MAC_MAX_SPEED) ? MAC_MAX_SPEED : times;
    _StartAgain();
}
int MACGetSpeed(void) { return speed; }
void MACSetTurbo(int times) { turbo = (times < 1) ? 1 : (times > 8) ? 8 : times; }
int MACGetTurbo(void) { return turbo; }

void MACPause(bool on) { paused = on;framesLeft = 0;_StartAgain(); }
bool MACIsPaused(void) { return paused; }
void MACRunFrames(uint32_t frames) { MACPause(true);framesLeft = frames; }
uint32_t MACFramesLeft(void) { return framesLeft; }
void MACDrawNextFrame(void) { drawNext = true; }
MACSTATISTICS *MACGetStatistics(void) { return &statistics; }

/**
 * @brief      Run a frame if it is time for one. Call it all the time.
 */
bool MACUpdate(void) {
    static uint64_t lastDrawn = 0;
    if (paused && framesLeft == 0) return false;
    const uint64_t now = COMClockMicroseconds();
    bool draw = true;
    if (speed != 0) {
        const uint64_t frameTime = MAC_FRAME * 1000000ull / MAC_CLOCK;
        uint64_t due = startTime + framesSince * MAC_FRAME * 1000000ull / MAC_CLOCK / speed;
        if (now < due) return false;
        if (now - due > frameTime * 10) { _StartAgain();due = now; }                // Far too late : start again from here.
        draw = now - due < frameTime || now - lastDrawn >= LATE_US;
    }
    if (speed != 1) draw = now - lastDrawn >= SEEN_US;
    if (!VIDReady()) draw = false;                                                  // Core 1 is still on the last one
    if (drawNext) { drawNext = false;draw = true; }
    #ifdef CPU_DEBUGGER
    static bool wasShowing = false;                                                 // Don't draw over its screen.
    const bool isShowing = DBGIsShowing();
    if (isShowing) draw = false; else if (wasShowing) VIDDrawAll();
    wasShowing = isShowing;
    #endif
    if (draw) { lastDrawn = now;statistics.drawn++; }
    MACRunFrame();
    if (draw) VIDDraw();
    if (DSKIsBusy() | FLPIsBusy()) STGLoading();                                                  // Flash the LED
    framesSince++;statistics.frames++;
    statistics.busy += COMClockMicroseconds() - now;
    if (framesLeft != 0) framesLeft--;
    return true;
}
