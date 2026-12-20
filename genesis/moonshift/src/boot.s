.section .vectors,"ax"
.global cart_header
cart_header:
.long 0x00ffff00,reset
.rept 62
.long fault
.endr
.ascii "SEGA GENESIS    "
.ascii "(C)M45  2026.DEC"
.org 0x120,32
.ascii "MOONSHIFT"
.org 0x150,32
.ascii "MOONSHIFT"
.org 0x180,32
.ascii "GM 00000003-02"
.word 0
.ascii "J"
.org 0x1a0,32
.long 0,0,0xff0000,0xffffff
.org 0x1f0,32
.ascii "JUE"
.org 0x200,32
.global reset
reset:
 move.w #0x2700,sr
 move.b 0xa10001,d0
 andi.b #15,d0
 beq 1f
 move.l #0x53454741,0xa14000
1:
 | The 68000 drives the YM2612 directly. Keep the Z80 stopped with
 | BUSREQ but release reset so the FM chip can run.
 move.w #0,0xa11200
 move.w #0x0100,0xa11100
 moveq #31,d0
1: dbra d0,1b
 move.w #0x0100,0xa11200
1:
 btst #0,0xa11100
 bne 1b
 lea 0xc00004,a1
 move.w (a1),d0
 lea regs(pc),a0
 move.w #0x8000,d0
 moveq #18,d1
1:
 move.b (a0)+,d0
 move.w d0,(a1)
 addi.w #256,d0
 dbra d1,1b
 move.b #0x9f,0xc00011
 move.b #0xbf,0xc00011
 move.b #0xdf,0xc00011
 move.b #0xff,0xc00011
 move.b #64,0xa10009
 move.b #64,0xa10003
 lea __bss_start,a0
 bra 2f
1:
 clr.l (a0)+
2:
 cmpa.l #__bss_end,a0
 blo 1b
 jsr main
fault:
 bra fault
| H40, 224 lines, 64 x 32 planes. No DMA, no interrupt handlers.
| A $C000, B $E000, sprites $F000, hscroll $FC00, window at $D000.
regs:
.byte 4,4,0x30,0x34,7,0x78,0,0,0,0,255,3,0x81,0x3f,0,2,1,0,0
.even
.text
.global wait_vblank,read_pad,stream
wait_vblank:
 lea 0xc00004,a0
1:
 move.w (a0),d0
 btst #3,d0
 bne 1b
2:
 move.w (a0),d0
 btst #3,d0
 beq 2b
 rts
read_pad:
 lea 0xa10003,a0
 moveq #0,d0
 move.b #0,(a0)
 nop
 nop
 move.b (a0),d0
 move.b #64,(a0)
 andi.w #48,d0
 lsl.w #2,d0
 move.b (a0),d1
 andi.w #63,d1
 or.w d1,d0
 eori.w #255,d0
 rts
| void stream(const u16 *p, unsigned count); count is 1..65535 words.
stream:
 movea.l 4(sp),a0
 move.w 10(sp),d0
 subq.w #1,d0
 lea 0xc00000,a1
1:
 move.w (a0)+,(a1)
 dbra d0,1b
 rts
.section .pictures,"a"
.global art
art:
.incbin "build/art.bin"
.text
| The distro libgcc contains 68020 branches. Use plain 68000 operations.
| Game coordinates and quotients are signed words. Score digits use
| subtraction, so there is no large-quotient division in this program.
.global __mulsi3,__divsi3,__modsi3
__divsi3:
 move.l 4(sp),d0
 divs.w 10(sp),d0
 ext.l d0
 rts
__modsi3:
 move.l 4(sp),d0
 divs.w 10(sp),d0
 swap d0
 ext.l d0
 rts
__mulsi3:
 move.w 4(sp),d0
 mulu.w 10(sp),d0
 move.w 8(sp),d1
 mulu.w 6(sp),d1
 add.w d1,d0
 swap d0
 clr.w d0
 move.w 6(sp),d1
 mulu.w 10(sp),d1
 add.l d1,d0
 rts
.section .note.GNU-stack,"",@progbits

.text
.global send_scroll
| 224 longwords of per-line A / B scroll, eight lines per iteration.
send_scroll:
 movea.l 4(sp),a0
 lea 0xc00000,a1
 moveq #27,d0
1:
 .rept 8
 move.l (a0)+,(a1)
 .endr
 dbra d0,1b
 rts
