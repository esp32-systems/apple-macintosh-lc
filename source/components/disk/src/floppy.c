// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      floppy.c
//      Purpose :   The floppy drive, and images of the disks in it.
//      Date :      28th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      An image has only the disk's sectors, so what is really on a track is made from them when the head is there : Apple's own
//      way for 400K and 800K disks, and the PC's (MFM) for 720K and 1.44M ones. What the Mac writes is turned back as it comes.
//
//      The disk goes round as the Mac reads it, so it is never kept waiting, and no byte is ever missed. Only when nothing is read
//      or written does it turn with the time.
//

#include "common_module.h"
#include "storage_module.h"
#include "maclc_module.h"
#include "disk_module.h"

#define TRACKS              (80)
#define MOST_SECTORS        (18)                                                    // On a side of a track
#define TRACK_SIZE          (12800)                                                 // More than any has
#define TAG_SIZE            (12)                                                    // With each sector, Apple's way
#define NIBBLES             (704)                                                   // Of a sector : its number, 699 of data, a sum of 4
#define HEADER              (84)                                                    // Before a DiskCopy 4.2 image

typedef struct {
    int32_t handle;                                                                 // -1 : none
    char name[FS_MAXFILENAMESIZE + 1];
    int sides,mfm;                                                                  // Sectors on a track if it is MFM, or 0
    uint32_t start,tags;                                                            // Where its data is in the file, and its tags (or 0)
    bool isProtected,isWritten;
} FLOPPY;

static FLOPPY disk = { .handle = -1 };
static bool isBusy = false;
static int track = 0,built = -1;                                                    // Where the head is, and what is in the buffer
static bool isMotorOn = false,isInwards = true,isMFM = false,isChanged = true;
static uint16_t *data = NULL;                                                       // The track, with these
static int length,position;                                                         // Its size, and where the head is on it
static uint8_t *sectors;                                                            // What is in the image, for it

static const uint8_t codes[64] = {                                                  // The 64 bytes that can be on a disk
    0x96,0x97,0x9A,0x9B,0x9D,0x9E,0x9F,0xA6,0xA7,0xAB,0xAC,0xAD,0xAE,0xAF,0xB2,0xB3,
    0xB4,0xB5,0xB6,0xB7,0xB9,0xBA,0xBB,0xBC,0xBD,0xBE,0xBF,0xCB,0xCD,0xCE,0xCF,0xD3,
    0xD6,0xD7,0xD9,0xDA,0xDB,0xDC,0xDD,0xDE,0xDF,0xE5,0xE6,0xE7,0xE9,0xEA,0xEB,0xEC,
    0xED,0xEE,0xEF,0xF2,0xF3,0xF4,0xF5,0xF6,0xF7,0xF9,0xFA,0xFB,0xFC,0xFD,0xFE,0xFF
};

bool FLPIsThere(void) { return disk.handle >= 0; }
const char *FLPGetName(void) { return FLPIsThere() ? disk.name : ""; }
bool FLPIsBusy(void) { const bool was = isBusy;isBusy = false;return was; }
void FLPFlush(void) { if (disk.isWritten && FLPIsThere()) FSSync(disk.handle);disk.isWritten = false; }

static void _Eject(void) {
    if (FLPIsThere()) FSClose(disk.handle);
    disk.handle = -1;disk.isWritten = false;built = -1;
}

bool FLPInsert(const char *name) {
    static const uint32_t sizes[] = { 409600,819200,737280,1474560 };
    _Eject();
    if (name == NULL || *name == '\0') return true;
    if (data == NULL) data = malloc(TRACK_SIZE * sizeof(uint16_t));
    if (sectors == NULL) sectors = malloc(MOST_SECTORS * (DSK_BLOCK + TAG_SIZE));
    if (data == NULL || sectors == NULL) return false;
    snprintf(disk.name,sizeof(disk.name),"%s",name);
    disk.isProtected = false;
    disk.handle = FSOpenMode(disk.name,FSMODE_READ | FSMODE_WRITE);
    if (disk.handle < 0) { disk.handle = FSOpenMode(disk.name,FSMODE_READ);disk.isProtected = true; }
    if (disk.handle < 0) { LOG("%s can't be opened",name);disk.handle = -1;return false; }
    uint32_t size = FSSize(disk.handle);
    uint8_t h[HEADER];
    disk.start = disk.tags = 0;
    if (size > HEADER && FSRead(disk.handle,h,HEADER) == HEADER && h[0x52] == 1 && h[0x53] == 0) {
        const uint32_t inside = (h[0x40] << 24) | (h[0x41] << 16) | (h[0x42] << 8) | h[0x43];
        const uint32_t tags = (h[0x44] << 24) | (h[0x45] << 16) | (h[0x46] << 8) | h[0x47];
        if (inside <= size - HEADER) {                                              // (It has sums, which writing would make wrong)
            disk.start = HEADER;disk.isProtected = true;
            if (tags >= inside / DSK_BLOCK * TAG_SIZE && tags <= size - HEADER - inside) disk.tags = HEADER + inside;
            size = inside;
        }
    }
    int type = 0;
    while (type < 4 && sizes[type] != size) type++;
    if (type == 4) { LOG("%s isn't the size of a floppy disk",name);_Eject();return false; }
    disk.sides = (type == 0) ? 1 : 2;disk.mfm = (type < 2) ? 0 : (type == 2) ? 9 : 18;
    isChanged = true;position = 0;
    return true;
}

// *******************************************************************************************
//
//                                      What is on a track
//
// *******************************************************************************************

static int _Sectors(void) { return disk.mfm ? disk.mfm : 12 - track / 16; }

static uint32_t _Block(int side,int sector) {                                       // Which it is of the image
    if (disk.mfm) return (track * 2 + side) * disk.mfm + sector;
    uint32_t before = 0;
    for (int t = 0;t < track;t++) before += 12 - t / 16;
    return before * disk.sides + side * _Sectors() + sector;
}

static uint16_t _CRC(uint16_t crc,uint8_t d) {
    crc ^= d << 8;
    for (int i = 0;i < 8;i++) crc = (crc & 0x8000) ? (crc << 1) ^ 0x1021 : crc << 1;
    return crc;
}

static void _Add(int count,uint16_t d) { while (count-- > 0 && length < TRACK_SIZE) data[length++] = d; }

static void _AddMFM(const uint8_t *d,int size,uint8_t type) {                       // With what is before, and its CRC
    _Add(12,0);_Add(3,0xA1 | FLP_MARK);_Add(1,type);
    uint16_t crc = _CRC(0xCDB4,type);
    for (int i = 0;i < size;i++) { _Add(1,d[i]);crc = _CRC(crc,d[i]); }
    _Add(1,crc >> 8);_Add(1,(crc & 0xFF) | FLP_GOOD);
}

static void _AddGCR(const uint8_t *tag,const uint8_t *d) {
    uint8_t a = 0,b = 0,c = 0;                                                      // The three sums
    for (int i = 0;i < TAG_SIZE + DSK_BLOCK;i += 3) {
        uint8_t v[3] = { 0,0,0 };
        const bool isLast = i + 2 == TAG_SIZE + DSK_BLOCK;
        for (int j = 0;j < (isLast ? 2 : 3);j++) v[j] = (i + j < TAG_SIZE) ? tag[i + j] : d[i + j - TAG_SIZE];
        int carry = a >> 7;
        a = (a << 1) | carry;
        carry += b + v[0];v[0] ^= a;b = carry;carry >>= 8;
        carry += c + v[1];v[1] ^= b;c = carry;carry >>= 8;
        if (!isLast) { carry += a + v[2];v[2] ^= c;a = carry; }
        _Add(1,codes[(v[0] >> 6 << 4) | (v[1] >> 6 << 2) | (v[2] >> 6)]);
        _Add(1,codes[v[0] & 0x3F]);_Add(1,codes[v[1] & 0x3F]);
        if (!isLast) _Add(1,codes[v[2] & 0x3F]);
    }
    _Add(1,codes[(b >> 6 << 4) | (c >> 6 << 2) | (a >> 6)]);
    _Add(1,codes[b & 0x3F]);_Add(1,codes[c & 0x3F]);_Add(1,codes[a & 0x3F]);
}

static void _Build(int side) {
    if (!FLPIsThere() || built == track * 2 + side) return;
    built = track * 2 + side;length = 0;
    const int count = _Sectors();
    uint8_t *tags = sectors + MOST_SECTORS * DSK_BLOCK;
    memset(sectors,0,MOST_SECTORS * (DSK_BLOCK + TAG_SIZE));
    const uint32_t block = _Block(side,0);
    isBusy = true;
    bool ok = side < disk.sides;
    if (ok) ok = FSSeek(disk.handle,disk.start + block * DSK_BLOCK) >= 0 && FSRead(disk.handle,sectors,count * DSK_BLOCK) == count * DSK_BLOCK;
    if (ok && disk.tags != 0) ok = FSSeek(disk.handle,disk.tags + block * TAG_SIZE) >= 0 && FSRead(disk.handle,tags,count * TAG_SIZE) == count * TAG_SIZE;
    if (!ok) _Add(9000,disk.mfm ? 0x4E : 0xFF);                                     // Nothing there
    else if (disk.mfm) {
        const int gap = (disk.mfm == 18) ? 101 : 80;
        _Add(80,0x4E);_Add(12,0);_Add(3,0xC2 | FLP_MARK);_Add(1,0xFC);_Add(50,0x4E);
        for (int i = 0;i < count;i++) {
            const uint8_t id[4] = { track,side,i + 1,2 };
            _AddMFM(id,4,0xFE);_Add(22,0x4E);
            _AddMFM(sectors + i * DSK_BLOCK,DSK_BLOCK,0xFB);_Add(gap,0x4E);
        }
        const int size = (disk.mfm == 18) ? 12500 : 6250;
        if (length < size) _Add(size - length,0x4E);
    } else for (int i = 0;i < count;i++) {
        const int sector = (i & 1) ? (count + 1) / 2 + i / 2 : i / 2;               // One, then the one half way on
        const uint8_t id[4] = { track & 0x3F,sector,(side << 5) | (track >> 6),(disk.sides == 2) ? 0x22 : 0x02 };
        _Add(54,0xFF);_Add(1,0xD5);_Add(1,0xAA);_Add(1,0x96);
        for (int j = 0;j < 4;j++) _Add(1,codes[id[j]]);
        _Add(1,codes[id[0] ^ id[1] ^ id[2] ^ id[3]]);_Add(1,0xDE);_Add(1,0xAA);
        _Add(6,0xFF);_Add(1,0xD5);_Add(1,0xAA);_Add(1,0xAD);_Add(1,codes[sector]);
        _AddGCR(tags + sector * TAG_SIZE,sectors + sector * DSK_BLOCK);
        _Add(1,0xDE);_Add(1,0xAA);
    }
    position %= length;
}

int FLPPeek(int side) {
    if (!FLPIsThere() || !isMotorOn) return -1;
    _Build(side);
    return data[position];
}

void FLPNext(void) { if (++position >= length) position = 0; }

bool FLPFindMark(int side) {
    if (FLPPeek(side) < 0 || !disk.mfm) return false;
    for (int i = 0;i < length;i++,FLPNext()) if (data[position] == (0xA1 | FLP_MARK)) return true;
    return false;
}

// *******************************************************************************************
//
//                                           Writing
//
// *******************************************************************************************

static uint8_t field[NIBBLES + 8];                                                  // What is being written : an address, or a sector
static int fieldSize = 0,wanted = 0;
static uint8_t fieldType;
static uint32_t last = 0;                                                           // The three before
static int lastSector = 0;                                                          // Whose address was written last, this time, or -1
static bool isWriting = false,isFormatting = false;

static void _Store(int side,int sector,const uint8_t *d) {
    if (sector < 0 || sector >= _Sectors() || side >= disk.sides || disk.isProtected) return;
    isBusy = disk.isWritten = true;
    if (FSSeek(disk.handle,_Block(side,sector) * DSK_BLOCK) < 0 || FSWrite(disk.handle,(void *)d,DSK_BLOCK) != DSK_BLOCK) LOG("%s can't be written",disk.name);
}

//
//      Formatting can make a double density disk another kind, so its image another size : it was 400K, 800K or 720K and is one of
//      the others. What was on it has gone in any case.
//
static void _SetKind(int sides,int mfm) {
    if ((sides == disk.sides && mfm == disk.mfm) || disk.isProtected) return;
    disk.sides = sides;disk.mfm = mfm;disk.isWritten = true;built = -1;
    const uint32_t blocks = mfm ? 1440 : sides * 800,now = FSSize(disk.handle) / DSK_BLOCK;
    uint8_t *zeros = calloc(1,DSK_BLOCK);
    bool ok = zeros != NULL && FSSeek(disk.handle,((blocks < now) ? blocks : now) * DSK_BLOCK) >= 0;
    if (blocks < now) ok = ok && FSTruncate(disk.handle) >= 0;
    for (uint32_t i = now;i < blocks && ok;i++) ok = FSWrite(disk.handle,zeros,DSK_BLOCK) == DSK_BLOCK;
    free(zeros);
    if (!ok) LOG("%s can't be made another size",disk.name);
}

static void _FieldGCR(int side) {
    static uint8_t values[256];
    if (values[0xFF] == 0) { memset(values,0xFF,sizeof(values));for (int i = 0;i < 64;i++) values[codes[i]] = i; }
    for (int i = 0;i < fieldSize;i++) if ((field[i] = values[field[i]]) > 63) return;
    if (fieldType == 0x96) { isFormatting = true;if (track == 0 && side == 0 && field[1] == 0) _SetKind((field[3] & 0x20) ? 2 : 1,0);return; }
    uint8_t d[TAG_SIZE + DSK_BLOCK + 1],a = 0,b = 0,c = 0;
    const uint8_t *p = field + 1;
    for (int i = 0;i < TAG_SIZE + DSK_BLOCK;i += 3) {
        const bool isLast = i + 2 == TAG_SIZE + DSK_BLOCK;
        const uint8_t top = *p++;
        int carry = a >> 7;
        a = (a << 1) | carry;
        d[i] = (((top << 2) & 0xC0) | *p++) ^ a;carry += b + d[i];b = carry;carry >>= 8;
        d[i + 1] = (((top << 4) & 0xC0) | *p++) ^ b;carry += c + d[i + 1];c = carry;carry >>= 8;
        if (!isLast) { d[i + 2] = (((top << 6) & 0xC0) | *p++) ^ c;a = carry + a + d[i + 2]; }
    }
    if (p[0] != ((b >> 6 << 4) | (c >> 6 << 2) | (a >> 6)) || p[1] != (b & 0x3F) || p[2] != (c & 0x3F) || p[3] != (a & 0x3F)) { LOG("A sector's sum is wrong");return; }
    _Store(side,field[0],d + TAG_SIZE);
}

static int _SectorBefore(void) {                                                    // Whose address is the last before the head
    for (int i = 0,p = position;i < length;i++) {
        p = (p == 0) ? length - 1 : p - 1;
        if (data[p] == 0xFE && data[(p == 0) ? length - 1 : p - 1] == (0xA1 | FLP_MARK)) return data[(p + 3) % length] - 1;
    }
    return -1;
}

void FLPWrite(int side,int d) {
    if (!FLPIsThere() || disk.isProtected || (!isMFM && disk.mfm == 18)) return;
    if (isMFM != (disk.mfm != 0)) _SetKind(2,isMFM ? 9 : 0);                        // (The Mac only does that to format it)
    if (FLPPeek(side) < 0) return;
    if (!isWriting) { isWriting = true;wanted = fieldSize = 0;last = 0;lastSector = disk.mfm ? _SectorBefore() : 0; }
    FLPNext();
    if (d & FLP_GOOD) { FLPNext();return; }                                         // Its CRC : 2
    if (wanted > 0 && !(d & FLP_MARK)) {
        field[fieldSize++] = d;
        if (fieldSize < wanted) return;
        wanted = 0;last = 0;
        if (!disk.mfm) _FieldGCR(side);
        else if (fieldType == 0xFE) lastSector = (field[0] == track && field[1] == side && field[3] == 2) ? field[2] - 1 : -1;
        else _Store(side,lastSector,field);
        return;
    }
    wanted = 0;
    if (disk.mfm) {
        if (last == (0xA1 | FLP_MARK) && (d == 0xFE || d == 0xFB)) { fieldType = d;fieldSize = 0;wanted = (d == 0xFE) ? 4 : DSK_BLOCK; }
        last = d;
    } else {
        last = ((last << 8) | d) & 0xFFFFFF;
        if (last == 0xD5AA96 || last == 0xD5AAAD) { fieldType = d;fieldSize = 0;wanted = (d == 0x96) ? 5 : NIBBLES; }
    }
}

//
//      The track is made again. The Mac checks that sector 0 comes after the end of a track it has formatted, with a good gap.
//
void FLPEndWrite(void) {
    if (!isWriting) return;
    if (isFormatting) position = 0;
    isWriting = isFormatting = false;built = -1;
}

// *******************************************************************************************
//
//                                      The drive's own lines
//
// *******************************************************************************************

static int _Speed(void) {                                                           // In turns a minute
    static const int speeds[] = { 394,429,472,525,590 };
    return isMFM ? 300 : speeds[track / 16];
}

/**
 * @brief      One of the 16 things it can be asked.
 *
 * @param[in]  what  CA0, CA1 and CA2, and SEL (8)
 */
bool FLPSense(int what) {
    const bool isThere = FLPIsThere(),isTurning = isMotorOn && isThere;
    const int64_t turn = (int64_t)MAC_CLOCK * 60 / _Speed();
    switch (what & 15) {
        case 0x0 : return !isInwards;
        case 0x1 : return true;                                                     // Stepping has finished
        case 0x2 : return !isMotorOn;
        case 0x3 : return !isChanged;
        case 0x4 : case 0xC :                                                       // The index : once a turn
            if (!isTurning) return false;
            return isWriting ? position < length / 50 : MACTime() % turn < turn / 50;
        case 0x5 : return true;                                                     // It can use 1.44M disks
        case 0x6 : return true;                                                     // Two sides
        case 0x7 : return false;                                                    // There is a drive
        case 0x8 : return !isThere;
        case 0x9 : return !(isThere && disk.isProtected);
        case 0xA : return track != 0;
        case 0xB : return isTurning && (MACTime() * 120 / turn) % 2 != 0;
        case 0xD : return isMFM;
        case 0xE : return !isTurning;
        case 0xF : return isThere && disk.mfm != 18;                                // It hasn't a high density disk's hole
    }
    return true;
}

void FLPCommand(int what) {
    switch (what & 15) {
        case 0x0 : isInwards = true;break;
        case 0x4 : isInwards = false;break;
        case 0x1 : if (isInwards && track < TRACKS - 1) track++; else if (!isInwards && track > 0) track--;break;
        case 0x2 : isMotorOn = true;break;
        case 0x6 : isMotorOn = false;break;
        case 0x7 : _Eject();isChanged = true;break;
        case 0x9 : isMFM = true;break;
        case 0xC : isChanged = false;break;
        case 0xD : isMFM = false;break;
    }
}
