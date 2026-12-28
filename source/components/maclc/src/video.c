// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      video.c
//      Purpose :   The picture, on the display : one and a half times its size.
//      Date :      28th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      Two of its lines are three on the display. Only what has changed is drawn. On the board, core 1 does it.
//

#include "maclc_module.h"
#include "display_module.h"
#ifndef RUNTIME
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_heap_caps.h"
static TaskHandle_t task = NULL;
#endif

#define MOST_LINES          (480)
#define MOST_BYTES          (1024)                                                  // Of a line of video RAM

static uint8_t *last;                                                               // The video RAM that was drawn
static uint32_t lastPalette[256];
static int lastMode = -1;
static volatile bool isDrawing = false,drawAll = true;

static int _LineBytes(void) { const int depth = mac.pseudo[0x10] & 7;return (depth >= 4) ? MACWidth() * 2 : MACWidth() >> (3 - depth); }
static int _Stride(void) { return ((mac.pseudo[0x10] & 7) >= 4) ? MACWidth() * 2 : 1024; }

static void _Widen(uint8_t *to,const uint8_t *a,const uint8_t *b,int width) {       // b is the same as a, or is mixed with it
    for (int x = 0;x < width;x += 2,a += 6,b += 6,to += 9) {
        for (int i = 0;i < 3;i++) {
            const int l = (a[i] + b[i]) >> 1,r = (a[i + 3] + b[i + 3]) >> 1;
            to[i] = l;to[i + 3] = (l + r) >> 1;to[i + 6] = r;
        }
    }
}

static void _Draw(void) {
    static uint8_t lines[2][640 * 3];
    const int width = MACWidth(),height = MACHeight(),bytes = _LineBytes(),stride = _Stride();
    const int left = (DSP_WIDTH - width * 3 / 2) / 2,top = (DSP_HEIGHT - height * 3 / 2) / 2,mode = (mac.pseudo[0x10] & 7) | (mac.monitor << 4);
    bool all = drawAll || mode != lastMode;
    drawAll = false;
    if (memcmp(lastPalette,mac.palette,sizeof(lastPalette)) != 0) { memcpy(lastPalette,mac.palette,sizeof(lastPalette));all = true; }
    if (mode != lastMode || all) {
        if (mode >> 4 != lastMode >> 4) { DSPFillRect(0,0,DSP_WIDTH,DSP_HEIGHT,0);DSPFlush(0,DSP_HEIGHT); }
        lastMode = mode;
    }
    for (int y = 0;y < height;y += 2) {
        uint8_t *was = last + y * MOST_BYTES * 2 / 2;
        const uint8_t *now = mac.vram + y * stride;
        const int size = (bytes > MOST_BYTES) ? MOST_BYTES : bytes;
        const bool isSame = !all && memcmp(was,now,size) == 0 && memcmp(was + MOST_BYTES,now + stride,size) == 0;
        if (isSame) continue;
        memcpy(was,now,size);memcpy(was + MOST_BYTES,now + stride,size);
        MACDrawLine(y,lines[0]);MACDrawLine(y + 1,lines[1]);
        for (int i = 0;i < 3;i++) {
            uint8_t *row = DSPRowBuffer();
            if (row == NULL) return;
            _Widen(row + left * 3,lines[i / 2],lines[(i + 1) / 2],width);
            DSPRowOutput(row,left * 3,width * 3 / 2 * 3,top + y / 2 * 3 + i,1);
        }
    }
}

#ifndef RUNTIME
static void _Task(void *p) {
    while (true) {
        ulTaskNotifyTake(pdTRUE,portMAX_DELAY);
        _Draw();
        __sync_synchronize();isDrawing = false;
    }
}
#endif

bool VIDInitialise(void) {
    #ifdef RUNTIME
    last = calloc(MOST_LINES,MOST_BYTES);
    return last != NULL;
    #else
    last = heap_caps_calloc(MOST_LINES,MOST_BYTES,MALLOC_CAP_SPIRAM);
    return last != NULL && xTaskCreatePinnedToCore(_Task,"video",4096,NULL,5,&task,1) == pdPASS;
    #endif
}

void VIDDrawAll(void) { drawAll = true; }
bool VIDReady(void) { return !isDrawing; }

void VIDDraw(void) {
    #ifdef RUNTIME
    _Draw();
    #else
    if (isDrawing) return;
    isDrawing = true;__sync_synchronize();
    xTaskNotifyGive(task);
    #endif
}
