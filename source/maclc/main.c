// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      main.c
//      Purpose :   The Macintosh LC.
//      Date :      28th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      In the runtime, options can be given : help.txt has them.
//
//          -do <list>          What to do, and when : <frame>:<what>, comma separated. key<USB code in hex> for 6 frames ; down<code>
//                              and up<code> ; m<x>/<y> moves the mouse ; at<x>/<y> puts the
//                              pointer there (it is quickened, moved) ; click ; press ; let (go) ; host<code>, one of the emulator's ;
//                              reset
//

#include <string.h>
#include <stdlib.h>
#include <time.h>
#include "macintosh.h"
#include "maclc_module.h"
#include "egret_module.h"
#include "disk_module.h"
#include "control_module.h"
#include "roms_module.h"
#include "input.h"
#include "menu.h"
#ifdef CPU_DEBUGGER
#include "cpu_debugger.h"
#endif
#ifndef RUNTIME
#include "esp_heap_caps.h"
#endif

#define FLAT_OUT_US     (14000)
#define FROM_1904       (2082844800)                                                // To 1970, in seconds
#define A_DATE          (1766880000)                                                // Before this, the clock hasn't been set

static ROMFILE roms[] = { { "350eacf0.rom",MAC_ROM_SIZE },{ NULL } };

static uint32_t framesWanted = 0,every = 0;
static const char *pictureFile = NULL,*typeText = NULL,*soundFile = NULL;
static char *toDo = NULL,*menuKeys = NULL;

static void _Sound(int16_t *stereo,int frames) { ASCFill(stereo,frames,SNDGetSampleFrequency()); }

/**
 * @brief      All of a file from the PC. NULL if it can't be read.
 */
static uint8_t *_ReadFile(const char *name,uint32_t *size) {
    FILE *f = fopen(name,"rb");
    if (f == NULL) { LOG("Can't read %s",name);return NULL; }
    fseek(f,0,SEEK_END);*size = ftell(f);fseek(f,0,SEEK_SET);
    uint8_t *data = malloc(*size + 1);
    if (data != NULL && fread(data,1,*size,f) != *size) { free(data);data = NULL; }
    fclose(f);
    return data;
}

static bool _LoadROM(void) {                                                        // -rom's, or the storage's, which is waited for
    for (int i = 0;i < COMArgumentCount();i++) {
        if (strcmp(COMArgument(i),"-rom") != 0 || COMArgument(i + 1) == NULL) continue;
        uint32_t size;
        uint8_t *rom = _ReadFile(COMArgument(i + 1),&size);
        const bool ok = rom != NULL && MACSetROM(rom,size);
        free(rom);
        if (ok) return true;
    }
    CTLSetWaiting(true);
    if (!ROMLoad("apple-macintosh-lc",roms,CTLUpdate) || !MACSetROM(roms->data,roms->size)) return false;
    ROMFree(roms);
    CTLSetWaiting(false);
    return true;
}

static void _Options(void) {
    for (int i = 0;i < COMArgumentCount();i++) {
        const char *option = COMArgument(i),*value = COMArgument(i + 1);
        #ifdef CPU_DEBUGGER
        if (strcmp(option,"-debug") == 0) DBGStartStopped();
        #endif
        if (value == NULL) continue;
        if (strncmp(option,"-disk",5) == 0 && option[5] >= '0' && option[5] < '0' + DSK_DISKS && !DSKInsert(option[5] - '0',value)) LOG("%s can't be used as a disk",value);
        if (strcmp(option,"-floppy") == 0 && !FLPInsert(value)) LOG("%s can't be used as a floppy disk",value);
        if (strcmp(option,"-ram") == 0 && !MACSetRAM(atoi(value))) LOG("It can have 2, 4, 6 or 10M");
        if (strcmp(option,"-monitor") == 0) MACSetMonitor(atoi(value) == 512 ? 2 : 6);
        if (strcmp(option,"-speed") == 0) MACSetSpeed(atoi(value));
        if (strcmp(option,"-turbo") == 0) MACSetTurbo(atoi(value));
        if (strcmp(option,"-frames") == 0) framesWanted = atoi(value);
        if (strcmp(option,"-screenshot") == 0) pictureFile = value;
        if (strcmp(option,"-every") == 0) every = atoi(value);
        if (strcmp(option,"-wav") == 0) soundFile = value;
        if (strcmp(option,"-type") == 0) typeText = value;
        if (strcmp(option,"-menu") == 0) menuKeys = strdup(value);
        if (strcmp(option,"-do") == 0) toDo = strdup(value);
    }
}

/**
 * @brief      The Mac's clock, from the PC's or the network's, when that has one.
 */
static void _SetClock(void) {
    static bool isSet = false;
    const time_t now = time(NULL);
    if (isSet || now < A_DATE) return;
    isSet = true;
    const struct tm t = *localtime(&now);                                           // (Windows has no localtime_r)
    int64_t away = (t.tm_hour * 3600 + t.tm_min * 60 + t.tm_sec) - (now % 86400);   // Of here, from UTC
    if (away > 14 * 3600) away -= 86400;
    if (away < -12 * 3600) away += 86400;
    EGRSetTime((uint32_t)(now + away + FROM_1904));
}

// *******************************************************************************************
//
//                                  For tests, on the PC
//
// *******************************************************************************************

static bool _SavePicture(const char *name) {
    FILE *f = fopen(name,"wb");
    if (f == NULL) { LOG("Can't write %s",name);return false; }
    fprintf(f,"P6\n%d %d\n255\n",DSP_WIDTH,DSP_HEIGHT);
    const uint8_t *p = DSPGetFrameBuffer();
    for (int i = 0;i < DSP_WIDTH * DSP_HEIGHT;i++,p += 3) { fputc(p[2],f);fputc(p[1],f);fputc(p[0],f); }
    return fclose(f) == 0;
}

static void _Type(void) {
    char *text = strdup(typeText),*to = text;
    for (const char *p = typeText;*p != '\0';p++) if (p[0] == '\\' && p[1] == 'n') { *to++ = '\n';p++; } else *to++ = *p;
    *to = '\0';
    ADBType(text);
    free(text);typeText = NULL;
}

static void _Do(const char *what,bool isDown) {
    if (strncmp(what,"host",4) == 0) INPKey(strtol(what + 4,NULL,16),0,isDown);     // One of the emulator's
    if (strncmp(what,"key",3) == 0) ADBKeyUSB(strtol(what + 3,NULL,16),isDown);
    if (strcmp(what,"click") == 0) ADBSetButton(isDown);
    if (!isDown) return;
    if (strncmp(what,"down",4) == 0) ADBKeyUSB(strtol(what + 4,NULL,16),true);
    if (strncmp(what,"up",2) == 0) ADBKeyUSB(strtol(what + 2,NULL,16),false);
    if (strcmp(what,"press") == 0) ADBSetButton(true);
    if (strcmp(what,"let") == 0) ADBSetButton(false);
    if (strcmp(what,"reset") == 0) MACReset(false);
    if (strncmp(what,"at",2) == 0 && strchr(what,'/') != NULL) {                    // The Mac's own : MTemp, RawMouse, and CrsrNew
        const uint32_t at = (atoi(strchr(what,'/') + 1) << 16) | atoi(what + 2);
        CPUWrite(0x828,at,4);CPUWrite(0x82C,at,4);CPUWrite(0x8CE,0xFF,1);
    }
    if (what[0] == 'm' && strchr(what,'/') != NULL) ADBMoveMouse(atoi(what + 1),atoi(strchr(what,'/') + 1));
}

static void _DoWhatIsDue(uint32_t frame) {
    if (toDo == NULL) return;
    char *list = strdup(toDo);
    for (char *p = strtok(list,",");p != NULL;p = strtok(NULL,",")) {
        char *what = strchr(p,':');
        if (what == NULL) continue;
        *what++ = '\0';
        const uint32_t at = atoi(p);
        if (frame == at || frame == at + 6) _Do(what,frame == at);
    }
    free(list);
}

static void _SaveSound(bool isEnd) {                                                // Instead of playing it
    static FILE *f = NULL;
    static uint32_t bytes = 0,carry = 0;
    if (f == NULL) {
        f = fopen(soundFile,"wb");
        if (f == NULL) { LOG("Can't write %s",soundFile);soundFile = NULL;return; }
        fseek(f,44,SEEK_SET);
    }
    static int16_t samples[2048];
    carry += 48000 * (MAC_FRAME / 100);
    const int count = carry / (MAC_CLOCK / 100);
    carry %= MAC_CLOCK / 100;
    _Sound(samples,count);
    bytes += fwrite(samples,1,count * 4,f);
    if (!isEnd) return;
    const uint32_t header[11] = { 0x46464952,bytes + 36,0x45564157,0x20746D66,16,0x00020001,48000,192000,0x00100004,0x61746164,bytes };
    fseek(f,0,SEEK_SET);
    fwrite(header,4,11,f);
    fclose(f);f = NULL;
}

// *******************************************************************************************

#ifdef CPU_DEBUGGER
static void _DebuggerReset(void) { MACReset(false); }
#endif

int MAINPROGRAM(void) {
    STGInitialise();
    DSPInitialise();
    HIDInitialise();
    SNDInitialise();
    if (!MACInitialise() || !VIDInitialise()) { LOG("Not enough memory");return 1; } // (Before it waits, and others take it)
    SETSetVolume(SETGetVolume());
    SETLoad();
    _Options();
    if (!_LoadROM()) return 1;
    PRMLoad();
    NETInitialise();
    if (soundFile == NULL) SNDSetSource(_Sound);
    INPInitialise();
    #ifdef CPU_DEBUGGER
    DBGSetMachine(CTLUpdate,_DebuggerReset);
    #endif
    EGRSetTime((uint32_t)(A_DATE + (int64_t)FROM_1904));
    MACReset(true);
    #ifndef RUNTIME
    LOG("Internal memory : %d free, %d of it for DMA",(int)heap_caps_get_free_size(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT),
        (int)heap_caps_get_free_size(MALLOC_CAP_INTERNAL | MALLOC_CAP_DMA));
    #endif
    LOG("Macintosh started");
    MACSTATISTICS *s = MACGetStatistics(),last = *s;
    int menuWaits = 0;
    while (COMAppRunning()) {
        const uint64_t from = COMClockMicroseconds();
        bool enough = false;
        CTLUpdate();
        _SetClock();
        if (MENUpdate()) {
            if (menuKeys != NULL && *menuKeys != '\0') {                            // (A test : a key at a time,
                INPKey(strtol(menuKeys,&menuKeys,16),0,true);
                if (*menuKeys == ',') menuKeys++;
            } else if (framesWanted != 0 && ++menuWaits > 3) break;                 // then it is left open for a picture)
            COMUpdate();continue;
        }
        menuWaits = 0;
        INPUpdate();
        while (MACUpdate()) {
            enough = framesWanted != 0 && s->frames >= framesWanted;
            PRMUpdate();
            _DoWhatIsDue(s->frames);
            if (typeText != NULL && s->frames >= 3000) _Type();
            if (soundFile != NULL) _SaveSound(enough);
            if (every != 0 && pictureFile != NULL && (s->frames + 1) % every == 0) MACDrawNextFrame();
            if (every != 0 && pictureFile != NULL && s->frames % every == 0) {
                char name[256];
                snprintf(name,sizeof(name),"%s-%05d.ppm",pictureFile,(int)s->frames);
                _SavePicture(name);
            }
            if (s->frames % 600 == 0 && framesWanted == 0) {
                LOG("%d%% busy, %d of 600 drawn",(int)((s->busy - last.busy) / (MAC_FRAME * 600ull * 10000 / MAC_CLOCK)),(int)(s->drawn - last.drawn));
                last = *s;
            }
            if (framesWanted != 0 && s->frames + 2 >= framesWanted) MACDrawNextFrame();
            if (enough || MACGetSpeed() != 0 || COMClockMicroseconds() - from >= FLAT_OUT_US) break;
        }
        if (enough) break;
        COMUpdate();
    }
    DSKFlush();FLPFlush();
    if (pictureFile != NULL && every == 0 && !_SavePicture(pictureFile)) return 1;
    return 0;
}
