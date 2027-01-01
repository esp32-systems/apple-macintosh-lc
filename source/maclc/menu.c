// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      menu.c
//      Purpose :   The menu : resetting, disks, and the settings.
//      Date :      28th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      Print Screen or F12 opens it, over the Mac's display, and the Mac stops (and is silent) while it is open.
//
//          Up, down                        Move
//          Return                          Do what is chosen, or change it
//          Left, right                     Change it
//          Delete                          Take the disk out
//          A letter, in a list             The next that starts with it
//          Print Screen, F12 or Escape     Close it
//
//      The keyboard's handler only puts keys in a queue. They are used by the task that runs the Mac, so
//      nothing changes in the middle of a frame. (From the C128's.)
//

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include "menu.h"
#include "input.h"
#include "maclc_module.h"
#include "disk_module.h"
#include "display_module.h"
#include "sound_module.h"
#include "storage_module.h"
#include "usb_keycodes.h"

#define COLUMNS         (60)                                                        // Characters across
#define ROWS            (29)                                                        // and down
#define FIRST_ROW       (2)                                                         // Of the items
#define VALUE_COLUMN    (22)                                                        // Where their values are
#define LIST_ROWS       (ROWS - FIRST_ROW - 2)                                      // Of the list of files
#define MAX_ENTRIES     (2560)
#define SCALE           (3)                                                         // Pixel size
#define CELL_WIDTH      (6 * SCALE)                                                 // A character's size
#define CELL_HEIGHT     (8 * SCALE)
#define BOX_WIDTH       ((COLUMNS + 2) * CELL_WIDTH)                                // With a character's border
#define BOX_HEIGHT      ((ROWS + 2) * CELL_HEIGHT)
#define BOX_X           ((DSP_WIDTH - BOX_WIDTH) / 2)
#define BOX_Y           ((DSP_HEIGHT - BOX_HEIGHT) / 2)
#define KEYS            (16)                                                        // In the queue, a power of 2

#define COLOUR_BORDER   (0x404040)
#define COLOUR_PAPER    (0x101018)
#define COLOUR_INK      (0xFFFFFF)
#define COLOUR_TITLE    (0xFFD800)
#define COLOUR_OTHER    (0x808080)

typedef struct {
    const char *name;                                                               // NULL for a gap
    void (*value)(char *buffer,int size);                                           // What it is now, or NULL
    void (*change)(int direction);                                                  // Left (-1) or right (1), or NULL
    void (*choose)(void);                                                           // Return, or NULL : the same as right
} ITEM;

typedef struct {
    char name[FS_MAXFILENAMESIZE+1];
    bool isDirectory;
    bool isOther;                                                                   // Not one that this can use
} ENTRY;


static bool open = false;
static bool changed = false;                                                        // It needs drawing.
static bool settingsChanged = false;                                                // They need saving.
static bool wasPaused = false;                                                      // Before it was opened
static int selected = 0;
static uint8_t keyQueue[KEYS];                                                      // From the keyboard's handler
static uint32_t keysIn = 0,keysOut = 0;
static bool browsing = false;                                                       // Choosing a file
static int browsingFor = 0;                                                         // Which disk
static ENTRY *entries = NULL;                                                       // What is in the directory
static int entryCount,entry,top;                                                    // How many, the one chosen, the first shown
static char directory[FS_MAXFILENAMESIZE+1] = "";                                   // Where it is looking
static char message[COLUMNS+1] = "";                                                // Said until the next key
static char text[ROWS][COLUMNS+1];                                                  // What is shown
static char shown[ROWS][COLUMNS];                                                   // What is on the display already
static uint8_t shownLit[ROWS];                                                         // and the row that is chosen
static bool drawBox = true;                                                         // None of it is

static void _Open(void);
static void _Close(void);

// *******************************************************************************************
//
//                                      What it can do
//
// *******************************************************************************************

static void _Say(const char *format,...) {
    va_list args;
    va_start(args,format);
    vsnprintf(message,sizeof(message),format,args);
    va_end(args);
}

static void _Reset(void) { _Close();MACReset(false); }
static void _PowerOff(void) { _Close();MACReset(true); }

static const char *_Last(const char *name) {                                        // Without its directory
    const char *slash = strrchr(name,'/');
    return (slash == NULL || slash[1] == '\0') ? name : slash + 1;
}

/**
 * @brief      A name in so many characters : a long one loses its middle, as which disk it is comes last.
 */
static void _Shorten(char *to,const char *name,int size) {
    const int length = strlen(name);
    if (length <= size) { strcpy(to,name);return; }
    const int end = size * 2 / 5,start = size - end - 2;
    sprintf(to,"%.*s..%s",start,name,name + length - end);
}

static void _Disk(int n,char *buffer,int size) {
    if (!DSKIsThere(n)) { snprintf(buffer,size,"None");return; }
    _Shorten(buffer,_Last(DSKGetName(n)),COLUMNS - VALUE_COLUMN);
}
static void _Floppy(char *buffer,int size) { if (FLPIsThere()) _Shorten(buffer,_Last(FLPGetName()),COLUMNS - VALUE_COLUMN); else snprintf(buffer,size,"None"); }
static void _Disk0(char *buffer,int size) { _Disk(0,buffer,size); }
static void _Disk1(char *buffer,int size) { _Disk(1,buffer,size); }
static void _Disk2(char *buffer,int size) { _Disk(2,buffer,size); }
static void _Disk3(char *buffer,int size) { _Disk(3,buffer,size); }

static void _RAM(char *buffer,int size) { snprintf(buffer,size,"%dM",MACGetRAM()); }
static void _ChangeRAM(int direction) {
    static const int sizes[] = { 2,4,6,10 };
    int i = 0;
    while (i < 3 && sizes[i] < MACGetRAM()) i++;
    MACSetRAM(sizes[(i + direction + 4) % 4]);_Say("Turn it off and on now");
}
static void _Monitor(char *buffer,int size) { snprintf(buffer,size,"%s",(MACGetMonitor() == 2) ? "512 x 384" : "640 x 480"); }
static void _ChangeMonitor(int direction) { MACSetMonitor(8 - MACGetMonitor());_Say("Turn it off and on now"); }

static void _Turbo(char *buffer,int size) { if (MACGetTurbo() == 1) snprintf(buffer,size,"68020, 16MHz"); else snprintf(buffer,size,"%d times as quick",MACGetTurbo()); }
static void _ChangeTurbo(int direction) { const int t = MACGetTurbo();MACSetTurbo(direction > 0 ? (t >= 8 ? 1 : t * 2) : (t <= 1 ? 8 : t / 2)); }

static void _Speed(char *buffer,int size) {
    const int speed = MACGetSpeed();
    if (speed > 1) snprintf(buffer,size,"%d times",speed);                          // (-speed or control.py)
    else snprintf(buffer,size,"%s",(speed == 0) ? "Flat out" : "Normal");
}
static void _ChangeSpeed(int direction) { MACSetSpeed(MACGetSpeed() == 1 ? 0 : 1); }

static void _Volume(char *buffer,int size) { snprintf(buffer,size,"%d%%",SETGetVolume()); }
static void _ChangeVolume(int direction) { SETSetVolume((SETGetVolume() / 10 * 10 + direction * 10 + 110) % 110); }
#define FLOPPY          (DSK_DISKS)                                                 // As which disk
static void _Browse(int what);
static void _BrowseFloppy(void) { if (FLPIsThere()) _Say("Put this one away on the Mac first"); else _Browse(FLOPPY); }
static void _Browse0(void) { _Browse(0); }
static void _Browse1(void) { _Browse(1); }
static void _Browse2(void) { _Browse(2); }
static void _Browse3(void) { _Browse(3); }

static const ITEM items[] = {
    { "Floppy",_Floppy,NULL,_BrowseFloppy },
    { "Hard disk 0",_Disk0,NULL,_Browse0 },
    { "Hard disk 1",_Disk1,NULL,_Browse1 },
    { "Hard disk 2",_Disk2,NULL,_Browse2 },
    { "Hard disk 3",_Disk3,NULL,_Browse3 },
    { NULL,NULL,NULL,NULL },
    { "Restart",NULL,NULL,_Reset },
    { "Off and on again",NULL,NULL,_PowerOff },
    { "Memory",_RAM,_ChangeRAM,NULL },
    { "Monitor",_Monitor,_ChangeMonitor,NULL },
    { "Processor",_Turbo,_ChangeTurbo,NULL },
    { "Speed",_Speed,_ChangeSpeed,NULL },
    { "Volume",_Volume,_ChangeVolume,NULL },
    { NULL,NULL,NULL,NULL },
    { "Close",NULL,NULL,_Close }
};

#define ITEMS           ((int)(sizeof(items) / sizeof(ITEM)))

#define DISKS_SHOWN     (5)                                                         // First in the list

// *******************************************************************************************
//
//                                       Choosing a file
//
// *******************************************************************************************

//
//      It lists the directories and the disks, and "(no disk)". The Mac only looks for hard disks when it starts, but sees a
//      floppy at once. Only what could be a floppy is listed for that.
//
#define NO_DISK         "(no disk)"
#define MOST_FLOPPY     (1600000)

static int _Compare(const void *a,const void *b) {
    const ENTRY *ea = a,*eb = b;
    if (ea->isDirectory != eb->isDirectory) return ea->isDirectory ? -1 : 1;
    if (ea->isOther != eb->isOther) return ea->isOther ? 1 : -1;
    return strcasecmp(ea->name,eb->name);
}

static const char *_Where(int what) { return (what == FLOPPY) ? FLPGetName() : DSKGetName(what); }

static bool _IsWanted(const char *name,uint32_t size) {
    static const char *types[] = { ".dsk",".img",".hda",".hdv",".image",".dc42",NULL };
    const char *type = strrchr(name,'.');
    if (type == NULL || (browsingFor == FLOPPY && size > MOST_FLOPPY)) return false;
    for (const char **t = types;*t != NULL;t++) if (strcasecmp(type,*t) == 0) return true;
    return false;
}

static void _AddEntry(const char *name,bool isDirectory) {
    strcpy(entries[entryCount].name,name);
    entries[entryCount].isOther = false;entries[entryCount++].isDirectory = isDirectory;
}

/**
 * @brief      Add what is in the directory. All of it is shown, so that one with nothing for this in it doesn't look
 *             empty. What can't be used is grey, after the rest, and doesn't take the last quarter of the room.
 */
static void _AddFound(const char *name,bool isDirectory,bool isWanted) {
    if (!isDirectory && !isWanted && entryCount >= MAX_ENTRIES * 3 / 4) return;
    _AddEntry(name,isDirectory);
    entries[entryCount - 1].isOther = !isDirectory && !isWanted;
}

static void _ReadDirectory(void) {
    entryCount = entry = top = 0;
    _AddEntry(NO_DISK,false);
    if (strcmp(directory,"/") != 0) _AddEntry("..",true);
    int first = entryCount;
    int32_t h = FSOpenDirectory(directory);
    if (h < 0) return;
    FSOBJECTINFO info;
    int32_t e;
    while (entryCount < MAX_ENTRIES && ((e = FSReadDirectory(h,&info)) == 0 || e == FSERR_BADNAME)) {
        if (e != 0 || info.name[0] == '.' || info.isHidden) continue;
        _AddFound(info.name,info.isDirectory,_IsWanted(info.name,info.size));
    }
    FSCloseDirectory(h);
    qsort(entries + first,entryCount - first,sizeof(ENTRY),_Compare);
}

static void _Browse(int what) {
    static char last[FS_MAXFILENAMESIZE+1] = "/";                                   // Where it was
    if (!STGIsAvailable()) { _Say("There is no storage");return; }
    if (entries == NULL) entries = malloc(sizeof(ENTRY) * MAX_ENTRIES);
    if (entries == NULL) { _Say("There is no memory for it");return; }
    FSOBJECTINFO info;
    if (directory[0] != '\0') strcpy(last,directory);
    else if (FSStatus("/software/apple-macintosh-lc",&info) == 0) strcpy(last,"/software/apple-macintosh-lc");
    browsingFor = what;
    if (_Where(what)[0] == '/' && strlen(_Where(what)) < sizeof(last)) {            // It starts where the disk is
        strcpy(last,_Where(what));
        char *slash = strrchr(last,'/');
        slash[(slash == last) ? 1 : 0] = '\0';
    }
    strcpy(directory,last);
    browsing = true;
    _ReadDirectory();
    for (int i = 0;i < entryCount;i++) {                                            // and on it
        const char *name = _Last(_Where(what));
        const int length = strlen(entries[i].name);
        if (strncmp(name,entries[i].name,length) == 0 && (name[length] == '\0' || name[length] == '#')) entry = i;
    }
}

/**
 * @brief      Return, on the list.
 */
static void _ChooseEntry(void) {
    if (entryCount == 0) return;
    ENTRY *e = &entries[entry];
    if (e->isOther) { _Say("That file can't be used here");return; }
    char name[FS_MAXFILENAMESIZE+1];
    if (e->isDirectory && strcmp(e->name,"..") == 0) {                              // Up a directory
        char *slash = strrchr(directory,'/');
        slash[slash == directory ? 1 : 0] = '\0';
        _ReadDirectory();
        return;
    }
    if (strlen(directory) + strlen(e->name) + 1 > FS_MAXFILENAMESIZE) { _Say("The name is too long");return; }
    strcpy(name,directory);
    if (name[1] != '\0') strcat(name,"/");
    strcat(name,e->name);
    if (e->isDirectory) { strcpy(directory,name);_ReadDirectory();return; }         // Into one
    const bool isNone = strcmp(e->name,NO_DISK) == 0;
    for (int i = 0;i < DSK_DISKS && !isNone;i++) if (i != browsingFor && strcasecmp(DSKGetName(i),name) == 0) { _Say("That is hard disk %d already",i);return; }
    if (browsingFor == FLOPPY) {                                                    // It isn't in the settings
        if (!FLPInsert(isNone ? NULL : name)) _Say("It isn't a floppy disk's image"); else browsing = false;
        return;
    }
    if (!DSKInsert(browsingFor,isNone ? NULL : name)) { _Say("It can't be used");return; }
    _Say("Turn it off and on now");
    settingsChanged = true;browsing = false;
}

// *******************************************************************************************
//
//                                         Drawing
//
// *******************************************************************************************

static void _Print(int row,int column,const char *s) {
    for (;*s != '\0' && column < COLUMNS;column++) text[row][column] = *s++;
}

/**
 * @brief      Draw a character on the frame buffer.
 */
static void _DrawCharacter(uint8_t *fb,int column,int row,uint8_t c,uint32_t ink,uint32_t paper) {
    uint8_t *start = fb + (BOX_Y + (row + 1) * CELL_HEIGHT) * DSP_STRIDE + (BOX_X + (column + 1) * CELL_WIDTH) * DSP_BYTES_PER_PIXEL;
    const uint8_t *glyph = commonFont + ((c < 0x20 || c > 0x7E ? '?' : c) - 0x20) * 5;
    for (int line = 0;line < CELL_HEIGHT;line++) {
        uint8_t *p = start + line * DSP_STRIDE;
        for (int i = 0;i < CELL_WIDTH;i++) {
            const bool on = i / SCALE < 5 && (glyph[i / SCALE] & (1 << (line / SCALE)));
            const uint32_t colour = on ? ink : paper;
            *p++ = colour;*p++ = colour >> 8;*p++ = colour >> 16;
        }
    }
}

/**
 * @brief      Is a row of the list a file that can't be used ?
 */
static bool _IsOther(int row) {
    const int i = top + row - FIRST_ROW;
    return browsing && row >= FIRST_ROW && row < FIRST_ROW + LIST_ROWS && i < entryCount && entries[i].isOther;
}

/**
 * @brief      Work out what is shown, and draw it.
 */
static void _Draw(void) {
    static int rows[ITEMS];                                                         // Where each is
    static const char *titles[] = { "Hard disk 0","Hard disk 1","Hard disk 2","Hard disk 3","","","","Floppy" };
    const char *title = !browsing ? "Macintosh LC" : titles[browsingFor];
    memset(text,' ',sizeof(text));
    for (int row = 0;row < ROWS;row++) text[row][COLUMNS] = '\0';
    _Print(0,(COLUMNS - (int)strlen(title)) / 2,title);
    if (browsing) {
        _Print(1,0,directory);
        if (entry < top) top = entry;
        if (entry >= top + LIST_ROWS) top = entry - LIST_ROWS + 1;
        for (int i = 0;i < LIST_ROWS && top + i < entryCount;i++) {
            char name[COLUMNS + 1];
            _Shorten(name,entries[top + i].name,COLUMNS - 3);
            _Print(FIRST_ROW + i,1,name);
            if (entries[top + i].isDirectory) _Print(FIRST_ROW + i,strlen(name) + 1,"/");
        }
        if (entryCount == 0) _Print(FIRST_ROW,1,"Nothing here");
    }
    for (int i = 0,row = FIRST_ROW;i < ITEMS && !browsing;i++) {
        rows[i] = row++;
        if (items[i].name == NULL) continue;
        _Print(rows[i],1,items[i].name);
        if (items[i].value != NULL) {
            char value[COLUMNS+1];
            items[i].value(value,sizeof(value));
            int column = COLUMNS - (int)strlen(value),first = strlen(items[i].name) + 2;
            if (column > VALUE_COLUMN) column = VALUE_COLUMN;                       // A long one starts further left
            _Print(rows[i],column < first ? first : column,value);
        }
    }
    _Print(ROWS - 2,(COLUMNS - (int)strlen(message)) / 2,message);
    const char *prompt = browsing ? "RETURN chooses, ESC goes back, a letter goes to it" : selected < DISKS_SHOWN ? "RETURN chooses a disk, DELETE takes it out" : "RETURN or arrows change, ESC closes";
    _Print(ROWS - 1,(COLUMNS - (int)strlen(prompt)) / 2,prompt);

    uint8_t *fb = DSPGetFrameBuffer();
    if (fb == NULL) return;
    if (drawBox) DSPFillRect(BOX_X,BOX_Y,BOX_WIDTH,BOX_HEIGHT,COLOUR_BORDER);
    for (int row = 0;row < ROWS;row++) {                                            // Only what has changed, or it flashes
        const bool lit = row == (browsing ? FIRST_ROW + entry - top : rows[selected]);
        const bool isOther = _IsOther(row);
        const uint8_t look = lit | (isOther << 1);
        if (!drawBox && look == shownLit[row] && memcmp(shown[row],text[row],COLUMNS) == 0) continue;
        memcpy(shown[row],text[row],COLUMNS);shownLit[row] = look;
        const uint32_t ink = isOther ? COLOUR_OTHER : lit ? COLOUR_PAPER : (row == 0) ? COLOUR_TITLE : COLOUR_INK,paper = lit ? COLOUR_INK : COLOUR_PAPER;
        for (int column = 0;column < COLUMNS;column++) _DrawCharacter(fb,column,row,text[row][column],ink,paper);
        if (!drawBox) DSPFlush(BOX_Y + (row + 1) * CELL_HEIGHT,CELL_HEIGHT);
    }
    if (drawBox) DSPFlush(BOX_Y,BOX_HEIGHT);
    drawBox = false;
}

// *******************************************************************************************
//
//                              Opening, closing, and its keys
//
// *******************************************************************************************

static void _Open(void) {
    if (open) return;
    open = changed = drawBox = true;browsing = false;selected = 0;message[0] = '\0';
    wasPaused = MACIsPaused();
    MACPause(true);SNDMute(true);
}

static void _Close(void) {
    if (!open) return;
    open = browsing = false;
    if (settingsChanged && !SETSave()) LOG("Can't save the settings");
    settingsChanged = false;
    MACPause(wasPaused);SNDMute(wasPaused);
    if (DSPGetFrameBuffer() != NULL) {                                              // (The picture may not cover it.)
        DSPFillRect(BOX_X,BOX_Y,BOX_WIDTH,BOX_HEIGHT,0);
        DSPFlush(BOX_Y,BOX_HEIGHT);
    }
    VIDDrawAll();MACDrawNextFrame();                                                             // (All of it)
}

/**
 * @brief      A key, when the list of files is shown.
 */
static void _BrowseKey(uint8_t code) {
    switch (code) {
        case KEY_UP:        entry--;break;
        case KEY_DOWN:      entry++;break;
        case KEY_PAGEUP:    entry -= LIST_ROWS;break;
        case KEY_PAGEDOWN:  entry += LIST_ROWS;break;
        case KEY_ENTER: case KEY_KPENTER: _ChooseEntry();break;
        case KEY_ESC:       browsing = false;break;
        default:
            if (code >= KEY_A && code <= KEY_Z) for (int i = 1;i <= entryCount;i++) { // Files, or directories if there are none
                const int e = (entry + i) % entryCount;
                if ((entries[e].name[0] | 0x20) == code - KEY_A + 'a') { entry = e;break; }
            }
    }
    if (entry >= entryCount) entry = entryCount - 1;
    if (entry < 0) entry = 0;
}

/**
 * @brief      A key, when the menu is.
 */
static void _MenuKey(uint8_t code) {
    const ITEM *item = &items[selected];
    int direction = (code == KEY_LEFT) ? -1 : 1;
    switch (code) {
        case KEY_UP: case KEY_DOWN:                                                 // Past any gap, and round
            direction = (code == KEY_UP) ? ITEMS - 1 : 1;
            do { selected = (selected + direction) % ITEMS; } while (items[selected].name == NULL);
            break;
        case KEY_ENTER: case KEY_KPENTER:
            if (item->choose != NULL) { item->choose();break; }
            // Fall through : the same as right
            __attribute__((fallthrough));
        case KEY_LEFT: case KEY_RIGHT:
            if (item->change != NULL) { item->change(direction);settingsChanged = true; }
            break;
        case KEY_DELETE:
            if (selected == 0) { if (FLPIsThere()) _Say("Out, but the Mac may still want it");FLPInsert(NULL); }
            else if (selected < DISKS_SHOWN) { DSKInsert(selected - 1,NULL);settingsChanged = true; }
            break;
        case KEY_ESC:
            _Close();break;
    }
}

/**
 * @brief      Use any keys pressed, and draw it if it has changed. Call it all the time.
 *
 * @return     true if it is open, so the Mac is stopped.
 */
bool MENUpdate(void) {
    while (keysOut != __atomic_load_n(&keysIn,__ATOMIC_ACQUIRE)) {
        const uint8_t code = keyQueue[keysOut++ % KEYS];
        if (code == KEY_SYSRQ || code == KEY_F12) { if (open) _Close(); else _Open(); }
        else if (open) {
            changed = true;message[0] = '\0';
            if (browsing) _BrowseKey(code); else _MenuKey(code);
        }
    }
    if (open && changed) { changed = false;_Draw(); }
    return open;
}

/**
 * @brief      A key has been pressed (in the keyboard's handler).
 *
 * @param[in]  code  Its USB code
 *
 * @return     true if it is for the menu, and the Mac shouldn't have it.
 */
bool MENKey(uint8_t code) {
    if (!open && code != KEY_SYSRQ && code != KEY_F12) return false;
    keyQueue[keysIn % KEYS] = code;
    __atomic_store_n(&keysIn,keysIn + 1,__ATOMIC_RELEASE);
    return true;
}
