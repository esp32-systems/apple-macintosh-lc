// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      egret.c
//      Purpose :   The Egret : what the Mac says to it, and what it says.
//      Date :      28th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      A real one is a 68HC05 with a program in it. This does what that does, as the Mac's ROM sees it. How it talks is in
//      documents/development/hardware.md, from a recording of the ROM with a real one's program.
//

#include <string.h>
#include "common_module.h"
#include "egret_module.h"

#define BYTE_OUT            (1200)                                                  // From the Mac's signal, to a byte having gone
#define BYTE_IN             (1300)                                                  // and to the next having come
#define THINKS              (9000)                                                  // Before it answers
#define ATTENTION           (3000)                                                  // From its line going down, to its first byte
#define BETWEEN             (12000)                                                 // One packet and the next
#define MAX_PACKET          (300)
#define SESSION             (0x20)                                                  // Port B, from the Mac
#define BYTE                (0x10)

typedef enum { IDLE,HEARING,THINKING,ASKING,WAITING,SPEAKING } STATE;               // WAITING : for the Mac to begin a session

static VIA *via;
static void (*hasChanged)(void);
static STATE state;
static int64_t due;
static uint8_t portB;
static bool isAsking,isByteGoing;
static uint8_t in[MAX_PACKET],out[MAX_PACKET];
static int inCount,outCount,outAt;
static int streamFrom;                                                              // An answer with no end, from here. -1 : it has one
static uint8_t memory[0x200];                                                       // Its own. The PRAM is the second half
static uint32_t seconds;
static int secondMode;                                                              // 3 : tell the Mac each second
static bool tickWaits,isFirstTick,isPolling,wantsReset;

uint8_t *EGRGetPRAM(void) { return memory + 0x100; }
bool EGRIsAsking(void) { return isAsking; }
int64_t EGRNext(void) { return due; }
void EGRSetTime(uint32_t s) { seconds = s; }
bool EGRWantsReset(void) { const bool wants = wantsReset;wantsReset = false;return wants; }

static void _Set(STATE s,int64_t when) { state = s;due = when;hasChanged(); }

void EGRInitialise(VIA *v,void (*changed)(void)) { via = v;hasChanged = changed; }

void EGRReset(int64_t now) {
    isAsking = isByteGoing = tickWaits = isPolling = wantsReset = false;
    portB = 0;inCount = outCount = outAt = 0;streamFrom = -1;secondMode = 0;
    ADBReset();
    _Set(IDLE,EGR_NEVER);
}

//
//      A byte through the VIA's shift register, with our clock.
//
static void _Shift(int value,uint64_t now) {                                        // -1 : the Mac's, which it has
    for (int i = 7;i >= 0;i--) {
        VIASetControlLine(via,VIA_CB1,false,now);
        if (value >= 0) VIASetControlLine(via,VIA_CB2,(value >> i) & 1,now);
        VIASetControlLine(via,VIA_CB1,true,now);
    }
}

static void _Begin(uint8_t kind,uint8_t flags,uint8_t command) { out[0] = kind;out[1] = flags;out[2] = command;outCount = 3;streamFrom = -1; }
static void _AddTime(void) { for (int i = 24;i >= 0;i -= 8) out[outCount++] = seconds >> i; }

/**
 * @brief      The Mac's packet is all here : do it, and make the answer.
 */
static void _Obey(void) {
    outCount = 0;outAt = 0;streamFrom = -1;
    if (inCount < 2) return;
    if (in[0] == 0) {                                                               // For the ADB
        uint8_t data[8];
        const int n = ADBCommand(in + 1,inCount - 1,data);
        _Begin(0,(n < 0) ? 2 : 0,in[1]);
        if (n > 0) { memcpy(out + outCount,data,n);outCount += n; }
        return;
    }
    if (in[0] != 1) { _Begin(2,1,in[1]);return; }                                   // It only knows two kinds
    const uint32_t address = (inCount >= 4) ? ((in[2] << 8) | in[3]) & 0x1FF : 0;
    _Begin(1,0,in[1]);
    switch (in[1]) {
        case 0x01 : isPolling = inCount > 2 && in[2] != 0;break;
        case 0x02 : streamFrom = address;break;                                     // Its memory
        case 0x03 : _AddTime();break;
        case 0x07 : streamFrom = 0x100 | (address & 0xFF);break;                    // PRAM
        case 0x08 : for (int i = 4;i < inCount;i++) if (((address + i - 4) & 0x1FF) >= 0x100) memory[(address + i - 4) & 0x1FF] = in[i];break;
        case 0x09 : if (inCount >= 6) seconds = ((uint32_t)in[2] << 24) | (in[3] << 16) | (in[4] << 8) | in[5];break;
        case 0x0C : for (int i = 4;i < inCount;i++) memory[0x100 | ((address + i - 4) & 0xFF)] = in[i];break;
        case 0x11 : wantsReset = true;break;
        case 0x1B : secondMode = (inCount > 2) ? in[2] : 0;tickWaits = isFirstTick = secondMode != 0;break;
        default   : break;                                                          // (Sound's filter, power, how often it polls)
    }
}

static void _Ask(int64_t now) { isAsking = true;_Set(ASKING,now + ATTENTION); }

//
//      Nothing is going on : has it something to say by itself ?
//
static void _LookForNews(int64_t now) {
    if (state != IDLE) return;
    if (!(tickWaits || (isPolling && ADBHasNews()))) { _Set(IDLE,EGR_NEVER);return; }
    if (due == EGR_NEVER) { _Set(IDLE,now + BETWEEN);return; }
    outAt = 0;
    if (tickWaits) {
        if (isFirstTick) { _Begin(1,0,3);_AddTime(); } else { out[0] = 3;outCount = 1;streamFrom = -1; }
        tickWaits = isFirstTick = false;
    } else {
        uint8_t command,data[8];
        const int n = ADBPoll(data,&command);
        _Begin(0,0x40,command);
        memcpy(out + outCount,data,n);outCount += n;
    }
    _Ask(now);
}

void EGRPoll(int64_t now) { if (due == EGR_NEVER) _LookForNews(now); }

void EGRSecond(int64_t now) {
    seconds++;
    if (secondMode != 0) tickWaits = true;
    _LookForNews(now);
}

void EGRPortB(uint8_t value,int64_t now) {
    const uint8_t rose = value & ~portB,fell = portB & ~value;
    portB = value;
    if (rose & SESSION) {
        if (state == WAITING) { state = SPEAKING;isByteGoing = true;_Set(SPEAKING,now + BYTE_IN); }
        else if (state != ASKING) { inCount = 0;isByteGoing = false;_Set(HEARING,EGR_NEVER); }
    }
    if (state == HEARING && (rose & BYTE)) { isByteGoing = true;_Set(HEARING,now + BYTE_OUT); }
    if (state == SPEAKING && (fell & BYTE) && (value & SESSION)) {
        if (streamFrom >= 0 || outAt < outCount) { isByteGoing = true;_Set(SPEAKING,now + BYTE_IN); }
    }
    if (fell & SESSION) {
        if (state == HEARING) _Set(THINKING,now + THINKS);
        if (state == SPEAKING) { isAsking = false;streamFrom = -1;_Set(IDLE,EGR_NEVER);_LookForNews(now); }
    }
}

void EGRRun(int64_t now,uint64_t viaTime) {
    if (now < due) return;
    due = EGR_NEVER;
    switch (state) {
        case HEARING :
            if (!isByteGoing) break;
            isByteGoing = false;
            if (inCount < MAX_PACKET) in[inCount++] = via->sr;
            _Shift(-1,viaTime);
            break;
        case THINKING :
            _Obey();
            if (outCount != 0) _Ask(now); else { _Set(IDLE,EGR_NEVER);_LookForNews(now); }
            break;
        case ASKING :
            _Shift(0,viaTime);
            _Set((portB & SESSION) ? SPEAKING : WAITING,(portB & SESSION) ? now + BYTE_IN : EGR_NEVER);
            isByteGoing = (portB & SESSION) != 0;
            break;
        case SPEAKING :
            if (!isByteGoing) break;
            isByteGoing = false;
            if (outAt < outCount) {
                _Shift(out[outAt++],viaTime);
                if (outAt == outCount && streamFrom < 0) isAsking = false;          // That was the last
            } else if (streamFrom >= 0) { _Shift(memory[streamFrom],viaTime);streamFrom = (streamFrom & 0x100) | ((streamFrom + 1) & 0xFF); }
            break;
        case IDLE : due = now;_LookForNews(now);break;
        default : break;
    }
    hasChanged();
}
