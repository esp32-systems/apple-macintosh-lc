// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      asc.c
//      Purpose :   The sound : the ASC, as it is in the V8. One queue of bytes, played at 22254.5Hz.
//      Date :      28th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************

#include "maclc_module.h"

#define FIFO                (0x400)
#define HALF                (0x200)
#define PLAYED              (4096)

static uint8_t fifo[FIFO],regs[0x40];
static uint32_t in,out;                                                             // Counts
static int8_t level;                                                                // What is coming out
static int64_t done;                                                                // Samples played, of the time so far
static int16_t played[PLAYED];
static volatile uint32_t playedIn;
static uint32_t playedOut;

static int64_t _Samples(int64_t now) { return now / MAC_SOUND_CYCLES; }
static void _Line(void) { MACSetLine(0x10,in - out < HALF); }

void ASCReset(void) { in = out = 0;level = 0;memset(regs,0,sizeof(regs));memset(fifo,0x80,sizeof(fifo));done = _Samples(MACTime()); }

void ASCRun(int64_t now) {
    const int64_t to = _Samples(now);
    uint32_t p = playedIn;
    for (;done < to;done++) {
        if (in != out) level = (int8_t)(fifo[out++ % FIFO] ^ 0x80);                 // (Empty, it stays where it was)
        played[p++ % PLAYED] = level * 200;
    }
    playedIn = p;
    _Line();
}

int64_t ASCNext(void) {                                                             // When it is half empty
    const uint32_t left = in - out;
    return (left < HALF) ? MAC_NEVER : (done + left - HALF + 2) * MAC_SOUND_CYCLES;
}

uint32_t ASCRead(uint32_t a) {
    if (a < 0x800) return fifo[a % FIFO];
    const uint32_t left = in - out;
    switch (a & 0x3F) {
        case 0x00 : return 0xE8;                                                    // Which kind it is
        case 0x01 : case 0x02 : case 0x03 : case 0x09 : case 0x29 : return 1;
        case 0x05 : case 0x07 : case 0x08 : return 0;
        case 0x04 : return (left < HALF ? 1 : 0) | (left == 0 || left == FIFO ? 2 : 0);
        default   : return regs[a & 0x3F];
    }
}

void ASCWrite(uint32_t a,uint8_t d) {
    if (a < 0x400) { if (in - out < FIFO) fifo[in++ % FIFO] = d;_Line(); }
    else if (a >= 0x800) {
        if ((a & 0x3F) == 3 && (d & 0x80)) in = out;                                // Empty it
        regs[a & 0x3F] = d;
    }
}

//
//      The Mac makes its samples a frame at a time, and they are taken in blocks by a clock that isn't quite the same. So some are
//      kept in hand, and if there come to be too many or too few, they are taken very slightly faster or slower. As in a real one,
//      a level that doesn't change isn't heard : it goes gently to nothing, so there is no click where a sound ends.
//
#define IN_HAND             (900)                                                   // About 40ms
#define FEW                 (400)
#define MANY                (1500)

void ASCFill(int16_t *stereo,int frames,int rate) {
    static uint32_t part = 0;
    static int last = 0;
    static int32_t middle = 0;                                                      // 256ths
    static bool isWaiting = true;
    const uint32_t waiting = playedIn - playedOut;
    if (waiting > PLAYED * 3 / 4) playedOut = playedIn - IN_HAND;                   // It has got behind
    if (waiting >= IN_HAND) isWaiting = false; else if (waiting == 0) isWaiting = true;
    const uint32_t whole = (uint32_t)rate * MAC_SOUND_CYCLES;
    const uint32_t step = (waiting > MANY) ? MAC_CLOCK + MAC_CLOCK / 256 : (waiting < FEW) ? MAC_CLOCK - MAC_CLOCK / 256 : MAC_CLOCK;
    for (int i = 0;i < frames;i++) {
        part += step;
        if (part >= whole) { part -= whole;if (!isWaiting && playedOut != playedIn) last = played[playedOut++ % PLAYED]; }
        middle += ((last << 8) - middle) / 2048;                                    // (About 4Hz)
        int v = last - (middle >> 8);
        if (v > 32767) v = 32767;
        if (v < -32768) v = -32768;
        *stereo++ = v;*stereo++ = v;
    }
}
