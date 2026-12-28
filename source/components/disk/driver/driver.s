; *******************************************************************************************
;
;       Name :      driver.s
;       Purpose :   The Macintosh's side of the emulator's disk driver
;       Date :      28th December 2026
;       Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
;
; *******************************************************************************************
;
;       A disk image of a volume by itself has no driver on it, so the emulator shows the Mac a disk with this one. The ROM reads
;       it and calls its start. It puts itself in the system's memory, and says there is a drive. Reading and writing are done by
;       the emulator (disk.c), when it is told where the request is.
;
;       make.py makes driver.h from this.
;
        .set    PORT,0x50F28000                         ; +0 What to do, +2 the answer, +4 A0, +8 A1, +12 which disk
        .set    UTableBase,0x11C
        .set    JIODone,0x8FC

;
;       (clang never finishes if it is given branches to choose the size of.)
;
        .macro  BRANCH to
        .short  0x6000
        .short  \to-.
        .endm
        .macro  BRANCHNE to
        .short  0x6600
        .short  \to-.
        .endm

start:  movem.l %d0-%d7/%a0-%a6,-(%sp)
        move.l  #end-driver,%d0                         ; Memory for the driver, in the system's heap
        .short  0xA71E                                  ; NewPtrSysClear
        cmpi.w  #0,%d0
        BRANCHNE failed
        move.l  %a0,%a3
        move.l  %a0,%a1
        lea     (driver,%pc),%a0
        move.l  #end-driver,%d0
        .short  0xA02E                                  ; BlockMove
        move.l  #PORT,%a4
        move.w  (12,%a4),%d7                            ; The SCSI number it was read from
        moveq   #-33,%d6                                ; Its driver number, -33 for disk 0
        sub.w   %d7,%d6
        move.l  %a3,%a0
        move.w  %d6,%d0
        .short  0xA03D                                  ; DrvrInstall
        cmpi.w  #0,%d0
        BRANCHNE failed
        move.w  %d7,%d0                                 ; It leaves some of the entry to us
        add.w   #32,%d0
        lsl.w   #2,%d0
        ext.l   %d0
        move.l  #UTableBase,%a0
        move.l  (%a0),%a0
        adda.l  %d0,%a0
        move.l  (%a0),%a0
        move.l  (%a0),%a0
        move.l  %a3,(%a0)
        move.w  (%a3),%d0
        or.w    #0x20,%d0                               ; It is open
        move.w  %d0,(4,%a0)
        moveq   #24,%d0                                 ; The drive, with 4 bytes of flags before it
        .short  0xA71E
        cmpi.w  #0,%d0
        BRANCHNE failed
        move.l  #0x00080000,(%a0)+                      ; A disk that doesn't come out
        move.w  #1,(4,%a0)                              ; Its size is two words
        move.l  %a0,(4,%a4)
        move.w  #5,(%a4)                                ; The emulator puts the size in
        move.w  %d7,%d0
        add.w   #8,%d0                                  ; Drives 8 to 14
        move.w  %d0,%d5
        lsl.l   #8,%d0
        lsl.l   #8,%d0
        move.w  %d6,%d0
        .short  0xA04E                                  ; AddDrive
        moveq   #7,%d0                                  ; A disk has been put in
        move.l  %d0,%a0
        moveq   #0,%d0
        move.w  %d5,%d0
        .short  0xA02F                                  ; PostEvent
failed: movem.l (%sp)+,%d0-%d7/%a0-%a6
        rts

driver: .short  0x4F00,0,0,0                            ; Reads, writes, control and status ; stays where it is
        .short  open-driver,prime-driver,control-driver,status-driver,open-driver
        .byte   8
        .ascii  ".EmuDisk"
        .byte   0
open:   moveq   #0,%d0
        rts
prime:  moveq   #1,%d0
        BRANCH  ask
control:
        moveq   #2,%d0
        BRANCH  ask
status: moveq   #3,%d0
ask:    move.l  %a2,-(%sp)
        move.l  #PORT,%a2
again:  .short  0x40E7                                  ; (An interrupt may use another disk's)
        .short  0x007C,0x0700                           ; MOVE SR,-(SP) ; ORI #$700,SR ; and below, MOVE (SP)+,SR
        move.l  %a0,(4,%a2)
        move.l  %a1,(8,%a2)
        move.w  %d0,(%a2)
        move.w  (2,%a2),%d0
        .short  0x46DF
        cmpi.w  #1,%d0                                  ; There is more of it : a piece at a time, as sound's interrupts
        BRANCHNE done                                   ; can't wait for all of a big one
        moveq   #4,%d0
        BRANCH  again
done:   ext.l   %d0
        move.l  (%sp)+,%a2
        btst    #1,(6,%a0)                              ; Is the caller waiting for just this ?
        BRANCHNE now
        move.l  %a0,-(%sp)                              ; The rest is the system's : go to where JIODone says
        move.l  #JIODone,%a0
        move.l  (%a0),%a0
        move.l  %a0,-(%sp)
        move.l  (4,%sp),%a0
        move.l  (%sp)+,(%sp)
now:    rts
end:
