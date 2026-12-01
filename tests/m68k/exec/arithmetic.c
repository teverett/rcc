// EXPECT: 255
// Multi-precision, multiply/divide, sign-extension and BCD arithmetic executed on a real 68000
// core: each check that holds sets one bit of the result.
int result;
int main() {
#if defined(__68000__) && !defined(__MC68328__)
    asm {
        moveq #0,d7
        ; 64-bit add: 0x1_FFFFFFFF + 1 = 0x2_00000000 via ADD.L/ADDX.L
        move.l #0xffffffff,d0
        moveq #1,d1
        moveq #1,d2
        moveq #0,d3
        add.l d2,d0
        addx.l d3,d1
        tst.l d0
        bne a_1
        cmpi.l #2,d1
        bne a_1
        bset #0,d7
    a_1:
        ; 64-bit subtract through memory: SUBX.L -(Ay),-(Ax)
        move.l #0,-(sp)
        move.l #1,-(sp)          ; minuend 0x1_00000000 at (sp): hi=1 lo=0
        move.l #1,-(sp)
        move.l #0,-(sp)          ; subtrahend 0x0_00000001: hi=0 lo=1
        lea 8(sp),a1             ; a1 -> subtrahend's end
        lea 16(sp),a2            ; a2 -> minuend's end
        move #0,ccr
        subx.l -(a1),-(a2)
        subx.l -(a1),-(a2)
        move.l 8(sp),d0          ; result hi
        move.l 12(sp),d1         ; result lo
        lea 16(sp),sp
        tst.l d0
        bne a_2
        cmpi.l #0xffffffff,d1
        bne a_2
        bset #1,d7
    a_2:
        ; MULU.W/MULS.W
        move.l #0xffff,d0
        mulu.w d0,d0
        cmpi.l #0xfffe0001,d0
        bne a_3
        moveq #-2,d0
        moveq #3,d1
        muls.w d1,d0
        cmpi.l #-6,d0
        bne a_3
        bset #2,d7
    a_3:
        ; DIVU.W/DIVS.W: remainder in the high word, quotient in the low
        move.l #100000,d0
        divu.w #7,d0
        cmpi.l #0x000537cd,d0
        bne a_4
        moveq #-100,d0
        moveq #7,d1
        divs.w d1,d0
        cmpi.l #0xfffefff2,d0
        bne a_4
        bset #3,d7
    a_4:
        ; NEG/NEGX and X propagation
        moveq #1,d0
        moveq #0,d1
        neg.l d0                 ; d0 = -1, X = 1
        negx.l d1                ; d1 = 0 - 0 - X = -1
        and.l d0,d1
        cmpi.l #-1,d1
        bne a_5
        bset #4,d7
    a_5:
        ; EXT.W/EXT.L/SWAP
        move.l #0x12345680,d0
        ext.w d0
        cmpi.l #0x1234ff80,d0
        bne a_6
        ext.l d0
        swap d0
        cmpi.l #0xff80ffff,d0
        bne a_6
        bset #5,d7
    a_6:
        ; DBRA loop: sum 1..10
        moveq #0,d0
        moveq #9,d1
        moveq #10,d2
    a_loop:
        add.l d2,d0
        subq.l #1,d2
        dbra d1,a_loop
        cmpi.l #55,d0
        bne a_7
        bset #6,d7
    a_7:
        ; ABCD/SBCD/NBCD
        move #0,ccr
        move.b #0x45,d0
        move.b #0x38,d1
        abcd d1,d0
        cmpi.b #0x83,d0
        bne a_8
        move #0,ccr
        sbcd d1,d0
        cmpi.b #0x45,d0
        bne a_8
        move #0,ccr
        move.b #1,d0
        nbcd d0
        cmpi.b #0x99,d0
        bne a_8
        bset #7,d7
    a_8:
        move.l d7,g_result
    }
#endif
    return result;
}
