// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      asc.c
//      Purpose :   The sound : the ASC, as it is in the V8. One queue of bytes, played at 22257Hz.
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
static int64_t done;                                                                // Samples played, of the time so far
static int16_t played[PLAYED];
static volatile uint32_t playedIn;
static uint32_t playedOut;

static int64_t _Samples(int64_t now) { return now * MAC_SOUND_RATE / MAC_CLOCK; }
static void _Line(void) { MACSetLine(0x10,in - out < HALF); }

void ASCReset(void) { in = out = 0;memset(regs,0,sizeof(regs));memset(fifo,0x80,sizeof(fifo));done = _Samples(MACTime()); }

void ASCRun(int64_t now) {
    const int64_t to = _Samples(now);
    uint32_t p = playedIn;
    for (;done < to;done++) {
        const int8_t v = fifo[out % FIFO] ^ 0x80;
        if (in != out) out++;
        played[p++ % PLAYED] = v * 200;
    }
    playedIn = p;
    _Line();
}

int64_t ASCNext(void) {                                                             // When it is half empty
    const uint32_t left = in - out;
    return (left < HALF) ? MAC_NEVER : (done + left - HALF + 2) * MAC_CLOCK / MAC_SOUND_RATE + 1;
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

void ASCFill(int16_t *stereo,int frames,int rate) {
    static uint32_t part = 0;
    static int16_t last = 0;
    if (playedIn - playedOut > PLAYED * 3 / 4) playedOut = playedIn - PLAYED / 3;   // It has got behind
    for (int i = 0;i < frames;i++) {
        part += MAC_SOUND_RATE;
        if (part >= (uint32_t)rate) { part -= rate;if (playedOut != playedIn) last = played[playedOut++ % PLAYED]; }
        *stereo++ = last;*stereo++ = last;
    }
}
