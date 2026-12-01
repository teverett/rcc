// EXPECT: 4095
// Instructions executed on a real 68000-family core through an asm block: each check that holds
// sets one bit of the result.
int result;
int main() {
#ifdef __MC68328__
    asm {
        moveq #0,d7
        ; 32x32 multiply from MULU.W partial products: low 32 bits of 0x12345 * 0x10003
        move.l #0x12345,d0
        move.l #0x10003,d1
        move.l d0,d2
        swap d2
        mulu.w d1,d2
        move.l d1,d3
        swap d3
        mulu.w d0,d3
        add.w d3,d2
        swap d2
        clr.w d2
        mulu.w d1,d0
        add.l d2,d0
        cmpi.l #0x234869cf,d0
        bne x_1
        bset #0,d7
    x_1:
        ; DIVU.W: 100000 / 7 = 14285 rem 5 (remainder in the high word)
        move.l #100000,d0
        divu.w #7,d0
        cmpi.l #0x000537CD,d0
        bne x_2
        bset #1,d7
    x_2:
        ; ABCD with extend: 0x19 + 0x28 = 0x47 (BCD)
        move #0,ccr
        moveq #0x19,d0
        moveq #0x28,d1
        abcd d0,d1
        cmpi.b #0x47,d1
        bne x_3
        bset #2,d7
    x_3:
        ; MOVEM round trip through -(sp)/(sp)+
        moveq #11,d1
        moveq #22,d2
        lea 33,a3
        movem.l d1-d2/a3,-(sp)
        moveq #0,d1
        moveq #0,d2
        suba.l a3,a3
        movem.l (sp)+,d1-d2/a3
        add.l d2,d1
        add.l a3,d1
        cmpi.l #66,d1
        bne x_4
        bset #3,d7
    x_4:
        ; MOVEP.L writes alternate bytes
        lea x_buf,a0
        move.l #0x11223344,d0
        movep.l d0,0(a0)
        move.b 2(a0),d1
        cmpi.b #0x22,d1
        bne x_5
        moveq #0,d2
        movep.w 4(a0),d2
        cmpi.w #0x3344,d2
        bne x_5
        bset #4,d7
    x_5:
        ; ROXL through X, ASR keeps the sign, LSR doesn't
        move #0x10,ccr
        moveq #0,d0
        roxl.l #1,d0
        moveq #-8,d1
        asr.l #2,d1
        moveq #-8,d2
        lsr.l #2,d2
        cmpi.l #1,d0
        bne x_6
        cmpi.l #-2,d1
        bne x_6
        cmpi.l #0x3ffffffe,d2
        bne x_6
        bset #5,d7
    x_6:
        ; BTST/BCHG/BCLR/BSET on memory and a register
        clr.b x_buf
        bset #3,x_buf
        bchg #0,x_buf
        bclr #3,x_buf
        moveq #31,d3
        moveq #0,d4
        bset d3,d4
        btst #0,x_buf
        beq x_7
        cmpi.l #0x80000000,d4
        bne x_7
        bset #6,d7
    x_7:
        ; DBRA loop runs count+1 times
        moveq #4,d0
        moveq #0,d1
    x_loop:
        addq.l #1,d1
        dbra d0,x_loop
        cmpi.l #5,d1
        bne x_8
        bset #7,d7
    x_8:
        ; Scc, EXG, EXT, SWAP, NEG/NOT
        moveq #5,d0
        cmpi.l #5,d0
        seq d1
        ext.w d1
        ext.l d1
        exg d1,d2
        neg.l d2
        moveq #0x12,d3
        swap d3
        not.l d3
        cmpi.l #1,d2
        bne x_9
        cmpi.l #0xffedffff,d3
        bne x_9
        bset #8,d7
    x_9:
        ; jump table through d8(PC,Xn) and JSR via a PC-relative label
        moveq #4,d1
        move.w x_jt(pc,d1.w),d1
        jmp x_jt(pc,d1.w)
    x_jt:
        dc.w x_c0-x_jt,x_c1-x_jt,x_c2-x_jt
    x_c0:
        bra x_10
    x_c1:
        bra x_10
    x_c2:
        jsr x_sub(pc)
        cmpi.l #77,d0
        bne x_10
        bset #9,d7
        bra x_10
    x_sub:
        moveq #77,d0
        rts
    x_10:
        ; CMPM over two strings, ADDX/SUBX multiprecision
        lea x_s1,a0
        lea x_s2,a1
        cmpm.b (a0)+,(a1)+
        bne x_11
        cmpm.b (a0)+,(a1)+
        beq x_11
        moveq #-1,d0
        moveq #0,d1
        moveq #1,d2
        moveq #0,d3
        add.l d2,d0
        addx.l d3,d1
        cmpi.l #1,d1
        bne x_11
        bset #10,d7
    x_11:
        ; LINK/UNLK frame and TAS
        move.l sp,d5
        link a5,#-16
        move.l d5,d6
        sub.l sp,d6
        unlk a5
        cmp.l sp,d5
        bne x_12
        cmpi.l #20,d6
        bne x_12
        clr.b x_buf
        tas x_buf
        cmpi.b #0x80,x_buf
        bne x_12
        bset #11,d7
        bra x_12
    x_buf:
        dc.l 0,0
    x_s1:
        dc.b "AB"
    x_s2:
        dc.b "AC"
    x_12:
        move.l d7,g_result
    }
#endif
    return result;
}
