// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      settings.c
//      Purpose :   The settings, and keeping them and the Mac's own on the storage.
//      Date :      28th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      The settings' file is maclc.cfg : a line for each, its name and value. A line that isn't known, or a value that can't be, is
//      ignored. It is written when the menu closes, if something was changed. The command line's options are used after it is read.
//      pram.bin is the 256 bytes the Mac keeps its own in, such as what the mouse does and which disk to start from.
//

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "menu.h"
#include "maclc_module.h"
#include "egret_module.h"
#include "disk_module.h"
#include "sound_module.h"
#include "storage_module.h"

#define DIRECTORY       "/software/apple-macintosh-lc"
#define FILE_NAME       DIRECTORY "/maclc.cfg"
#define PRAM_NAME       DIRECTORY "/pram.bin"
#define FILE_SIZE       (2048)                                                      // The most that is read
#define USUAL_VOLUME    (70)

static int volume = USUAL_VOLUME;

int SETGetVolume(void) { return volume; }
void SETSetVolume(int percent) { volume = percent;SNDSetVolume(percent); }
static void _SetRAM(int n) { MACSetRAM(n); }

static const struct {
    const char *name;
    int low,high;                                                                   // What it can be
    int (*get)(void);
    void (*set)(int value);
} settings[] = {
    { "ram",2,10,MACGetRAM,_SetRAM },                                               // Megabytes
    { "monitor",2,6,MACGetMonitor,MACSetMonitor },                                  // 2 : 512 x 384, 6 : 640 x 480
    { "turbo",1,8,MACGetTurbo,MACSetTurbo },
    { "volume",0,100,SETGetVolume,SETSetVolume }
};
#define SETTINGS        ((int)(sizeof(settings) / sizeof(settings[0])))

/**
 * @brief      Read the settings, if there are any. The storage must have been started.
 */
void SETLoad(void) {
    char data[FILE_SIZE+1];
    int32_t h = STGIsAvailable() ? FSOpenMode(FILE_NAME,FSMODE_READ) : -1;
    if (h < 0) return;
    int32_t size = FSRead(h,data,FILE_SIZE);
    FSClose(h);
    data[size < 0 ? 0 : size] = '\0';
    for (char *line = strtok(data,"\r\n");line != NULL;line = strtok(NULL,"\r\n")) {
        char *value = strchr(line,' ');
        if (value == NULL) continue;
        *value++ = '\0';
        const int number = atoi(value);
        if (strncmp(line,"disk",4) == 0 && line[4] >= '0' && line[4] < '0' + DSK_DISKS && value[0] != '\0' && !DSKInsert(line[4] - '0',value)) LOG("There is no %s",value);
        for (int i = 0;i < SETTINGS;i++)
            if (strcmp(line,settings[i].name) == 0 && number >= settings[i].low && number <= settings[i].high) settings[i].set(number);
    }
}

static bool _Write(const char *name,const void *data,int size) {
    if (STGIsAvailable()) FSCreateDirectory("/software"),FSCreateDirectory(DIRECTORY);
    int32_t h = STGIsAvailable() ? FSOpenMode((char *)name,FSMODE_WRITE | FSMODE_CREATE) : -1;
    if (h < 0) return false;
    const bool ok = FSWrite(h,(void *)data,size) == size;
    return FSClose(h) >= 0 && ok;
}

bool SETSave(void) {
    char data[FILE_SIZE];
    int size = 0;
    for (int i = 0;i < SETTINGS;i++) size += snprintf(data + size,sizeof(data) - size,"%s %d\n",settings[i].name,settings[i].get());
    for (int i = 0;i < DSK_DISKS;i++) if (DSKGetName(i)[0] == '/') size += snprintf(data + size,sizeof(data) - size,"disk%d %s\n",i,DSKGetName(i));
    return size < (int)sizeof(data) && _Write(FILE_NAME,data,size);
}

// *******************************************************************************************

static uint8_t saved[EGR_PRAM_SIZE];

void PRMLoad(void) {
    int32_t h = STGIsAvailable() ? FSOpenMode(PRAM_NAME,FSMODE_READ) : -1;
    if (h >= 0) { if (FSRead(h,saved,EGR_PRAM_SIZE) == EGR_PRAM_SIZE) memcpy(EGRGetPRAM(),saved,EGR_PRAM_SIZE);FSClose(h); }
    memcpy(saved,EGRGetPRAM(),EGR_PRAM_SIZE);
}

void PRMUpdate(void) {                                                              // When it has been the same for 2 seconds
    static uint8_t last[EGR_PRAM_SIZE];
    static int frames = 0;
    if (memcmp(last,EGRGetPRAM(),EGR_PRAM_SIZE) != 0) { memcpy(last,EGRGetPRAM(),EGR_PRAM_SIZE);frames = 0; }
    if (++frames != 120) return;
    DSKFlush();FLPFlush();
    if (memcmp(saved,last,EGR_PRAM_SIZE) != 0) { memcpy(saved,last,EGR_PRAM_SIZE);_Write(PRAM_NAME,saved,EGR_PRAM_SIZE); }
}
