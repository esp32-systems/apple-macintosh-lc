// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      disk.c
//      Purpose :   Hard disk images, and the emulator's side of its disk driver.
//      Date :      28th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************

#include "common_module.h"
#include "storage_module.h"
#include "maclc_module.h"
#include "disk_module.h"
#include "driver.h"

#define ADDED               (96)                                                    // Blocks before a volume by itself
#define DRIVER_AT           (64)
#define MOST                (32)                                                    // Blocks at a time

typedef struct {
    int32_t handle;                                                                 // -1 : none
    char name[FS_MAXFILENAMESIZE + 1];
    uint32_t blocks,added;                                                          // Of the file, and before it
    uint32_t at;                                                                    // Where the file is (or ~0)
    bool isProtected,isWritten;
} DISK;

static DISK disks[DSK_DISKS];
static bool isStarted = false,isBusy = false;
static int lastDriver = 0;                                                          // The disk whose driver was read last

static void _Start(void) { if (!isStarted) { isStarted = true;for (int i = 0;i < DSK_DISKS;i++) disks[i].handle = -1; } }

bool DSKIsThere(int disk) { _Start();return disk >= 0 && disk < DSK_DISKS && disks[disk].handle >= 0; }
const char *DSKGetName(int disk) { return DSKIsThere(disk) ? disks[disk].name : ""; }
uint32_t DSKBlocks(int disk) { return DSKIsThere(disk) ? disks[disk].blocks + disks[disk].added : 0; }
bool DSKIsBusy(void) { const bool was = isBusy;isBusy = false;return was; }
void DSKFlush(void) { for (int i = 0;i < DSK_DISKS;i++) if (DSKIsThere(i) && disks[i].isWritten) { FSSync(disks[i].handle);disks[i].isWritten = false; } }

static bool _File(DISK *d,uint32_t block,int count,uint8_t *data,bool isWrite) {
    if (block + count > d->blocks) return false;
    isBusy = true;
    if (d->at != block && FSSeek(d->handle,block * DSK_BLOCK) < 0) { d->at = ~0;return false; }
    const int32_t size = count * DSK_BLOCK,done = isWrite ? FSWrite(d->handle,data,size) : FSRead(d->handle,data,size);
    d->at = (done == size) ? block + count : ~0;
    if (isWrite) d->isWritten = true;
    return done == size;
}

bool DSKInsert(int disk,const char *name) {
    _Start();
    if (disk < 0 || disk >= DSK_DISKS) return false;
    DISK *d = &disks[disk];
    if (d->handle >= 0) { FSClose(d->handle);d->handle = -1; }
    if (name == NULL || *name == '\0') return true;
    memset(d,0,sizeof(DISK));
    snprintf(d->name,sizeof(d->name),"%s",name);
    d->handle = FSOpenMode(d->name,FSMODE_READ | FSMODE_WRITE);
    if (d->handle < 0) { d->handle = FSOpenMode(d->name,FSMODE_READ);d->isProtected = true; }
    if (d->handle < 0) { LOG("%s can't be opened",name);d->handle = -1;return false; }
    d->blocks = (uint32_t)FSSize(d->handle) / DSK_BLOCK;d->at = ~0;
    FSFastSeek(d->handle);
    uint8_t *b = malloc(DSK_BLOCK * 3);
    const bool ok = b != NULL && d->blocks > 3 && _File(d,0,3,b,false);
    const bool isDisk = ok && b[0] == 'E' && b[1] == 'R';
    const bool isVolume = ok && ((b[1024] == 'B' && b[1025] == 'D') || (b[1024] == 'H' && b[1025] == '+'));
    free(b);
    if (!isDisk && !isVolume) LOG("%s isn't a Macintosh disk, or is blank",name);
    if (isVolume && !isDisk) d->added = ADDED;
    return ok;
}

// *******************************************************************************************
//
//                              What is before a volume by itself
//
// *******************************************************************************************

static void _Put(uint8_t *p,uint32_t v,int bytes) { while (bytes-- > 0) *p++ = v >> (bytes * 8); }

static void _Added(const DISK *d,uint32_t block,uint8_t *b) {
    static const char *names[] = { "Apple","Driver","MacOS" },*types[] = { "Apple_partition_map","Apple_Driver","Apple_HFS" };
    const uint32_t starts[] = { 1,DRIVER_AT,ADDED },sizes[] = { DRIVER_AT - 1,ADDED - DRIVER_AT,d->blocks };
    memset(b,0,DSK_BLOCK);
    if (block == 0) {                                                               // Which blocks have the driver
        _Put(b,0x4552,2);_Put(b + 2,DSK_BLOCK,2);_Put(b + 4,d->blocks + d->added,4);
        _Put(b + 8,1,2);_Put(b + 10,1,2);
        _Put(b + 16,1,2);_Put(b + 18,DRIVER_AT,4);_Put(b + 22,(sizeof(driver) + DSK_BLOCK - 1) / DSK_BLOCK,2);_Put(b + 24,1,2);
    } else if (block < 4) {
        const int n = block - 1;
        _Put(b,0x504D,2);_Put(b + 4,3,4);_Put(b + 8,starts[n],4);_Put(b + 12,sizes[n],4);
        strcpy((char *)b + 16,names[n]);strcpy((char *)b + 48,types[n]);
        _Put(b + 84,sizes[n],4);_Put(b + 88,(n == 1) ? 0x7F : 0x37,4);
        if (n == 1) { _Put(b + 96,sizeof(driver),4);strcpy((char *)b + 120,"68000"); }
    } else if (block >= DRIVER_AT) {
        const uint32_t at = (block - DRIVER_AT) * DSK_BLOCK;
        if (at < sizeof(driver)) memcpy(b,driver + at,(sizeof(driver) - at < DSK_BLOCK) ? sizeof(driver) - at : DSK_BLOCK);
    }
}

bool DSKRead(int disk,uint32_t block,int count,uint8_t *data) {
    if (!DSKIsThere(disk)) return false;
    DISK *d = &disks[disk];
    while (count > 0 && block < d->added) {
        if (block == DRIVER_AT) lastDriver = disk;
        _Added(d,block++,data);count--;data += DSK_BLOCK;
    }
    return count == 0 || _File(d,block - d->added,count,data,false);
}

bool DSKWrite(int disk,uint32_t block,int count,const uint8_t *data) {
    if (!DSKIsThere(disk) || disks[disk].isProtected || block < disks[disk].added) return false;
    return _File(&disks[disk],block - disks[disk].added,count,(uint8_t *)data,true);
}

// *******************************************************************************************
//
//                                      The Mac's driver
//
// *******************************************************************************************

#define IO_TRAP             (6)                                                     // In a request
#define IO_RESULT           (16)
#define IO_BUFFER           (32)
#define IO_WANTED           (36)
#define IO_DONE             (40)
#define CS_CODE             (26)
#define CS_PARAMETER        (28)
#define DCE_POSITION        (16)                                                    // In a driver's entry
#define DCE_NUMBER          (24)

#define ERR_CONTROL         (-17)
#define ERR_STATUS          (-18)
#define ERR_READ            (-19)
#define ERR_WRITE           (-20)
#define ERR_PARAMETER       (-50)
#define ERR_PROTECTED       (-44)
#define ERR_OFFLINE         (-65)

static uint8_t port[16];
static uint8_t buffer[MOST * DSK_BLOCK];

static uint32_t _Long(int reg) { return ((uint32_t)port[reg] << 24) | (port[reg + 1] << 16) | (port[reg + 2] << 8) | port[reg + 3]; }

//
//      A piece of a request, of 16K at most. The driver asks for the next while the answer is 1, so interrupts aren't held up.
//
static int _Transfer(int disk,uint32_t request,uint32_t entry,bool isFirst) {
    DISK *d = &disks[disk];
    if (isFirst) CPUWrite(request + IO_DONE,0,4);
    const uint32_t done = CPURead(request + IO_DONE,4),left = CPURead(request + IO_WANTED,4) - done,at = CPURead(request + IO_BUFFER,4) + done;
    const uint32_t block = CPURead(entry + DCE_POSITION,4) / DSK_BLOCK;
    const bool isWrite = (CPURead(request + IO_TRAP,2) & 0xFF) == 3;
    if ((left | CPURead(entry + DCE_POSITION,4)) & (DSK_BLOCK - 1)) return ERR_PARAMETER;
    if (isWrite && d->isProtected) return ERR_PROTECTED;
    if (left == 0) return 0;
    const int count = (left > sizeof(buffer)) ? MOST : left / DSK_BLOCK,size = count * DSK_BLOCK;
    if (isWrite) { MACCopyFrom(buffer,at,size);if (!_File(d,block,count,buffer,true)) return ERR_WRITE; }
    else { if (!_File(d,block,count,buffer,false)) return ERR_READ;MACCopyTo(at,buffer,size); }
    CPUWrite(request + IO_DONE,done + size,4);
    CPUWrite(entry + DCE_POSITION,(block + count) * DSK_BLOCK,4);
    CPUTakeCycles(size * 4 * MACGetTurbo());
    return (left == (uint32_t)size) ? 0 : 1;
}

static int _Do(int what) {
    const uint32_t request = _Long(4),entry = _Long(8);
    if (what == 5) {                                                                // The size of the disk whose driver this is, for its drive
        if (DSKIsThere(lastDriver)) { CPUWrite(request + 12,disks[lastDriver].blocks & 0xFFFF,2);CPUWrite(request + 14,disks[lastDriver].blocks >> 16,2); }
        return 0;
    }
    const int disk = -33 - (int16_t)CPURead(entry + DCE_NUMBER,2);
    if (!DSKIsThere(disk)) return ERR_OFFLINE;
    const int code = CPURead(request + CS_CODE,2);
    if (what == 1 || what == 4) return _Transfer(disk,request,entry,what == 1);
    if (what == 2) {
        if (code == 23) { CPUWrite(request + CS_PARAMETER,1,4);return 0; }          // What it is : a hard disk
        return (code == 1 || code == 5 || code == 65) ? 0 : ERR_CONTROL;
    }
    if (what == 3 && code == 8) {                                                   // As a drive's entry
        CPUWrite(request + CS_PARAMETER,0,2);
        CPUWrite(request + CS_PARAMETER + 2,((disks[disk].isProtected ? 0x80 : 0) << 8) | 8,2);
        CPUWrite(request + CS_PARAMETER + 4,0,4);
        return 0;
    }
    return ERR_STATUS;
}

uint8_t DSKReadPort(int reg) { return (reg == 13) ? lastDriver : (reg == 12) ? 0 : port[reg & 15]; }

void DSKWritePort(int reg,uint8_t d) {
    port[reg & 15] = d;
    if (reg != 1) return;
    const int result = _Do(d);
    port[2] = result >> 8;port[3] = result;
}
