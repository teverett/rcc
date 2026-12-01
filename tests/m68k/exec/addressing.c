// EXPECT: 255
// Every 68000 addressing mode used for real loads and stores on a real 68000 core: each check
// that holds sets one bit of the result.
int buf[8];
int result;
int main() {
#if defined(__68000__) && !defined(__MC68328__)
    asm {
        moveq #0,d7
        ; (An)+ stores, -(An) and d16(An) loads
        lea g_buf,a1
        move.l #0x11111111,(a1)+
        move.l #0x22222222,(a1)+
        move.l -(a1),d0
        lea g_buf,a0
        cmp.l 4(a0),d0
        bne b_1
        cmpi.l #0x22222222,d0
        bne b_1
        bset #0,d7
    b_1:
        ; d8(An,Xn.w) and d8(An,Xn.l) with a negative index
        moveq #4,d1
        move.l 0(a0,d1.w),d2
        lea 8(a0),a2
        moveq #-8,d3
        move.l (a2,d3.l),d4
        cmpi.l #0x22222222,d2
        bne b_2
        cmpi.l #0x11111111,d4
        bne b_2
        bset #1,d7
    b_2:
        ; d16(PC) and d8(PC,Xn) reads from a table in the code
        bra.s b_skip
    b_table:
        dc.w 100,200,300
    b_skip:
        lea b_table(pc),a2
        move.w 4(a2),d0
        moveq #2,d1
        move.w b_table(pc,d1.w),d2
        cmpi.w #300,d0
        bne b_3
        cmpi.w #200,d2
        bne b_3
        bset #2,d7
    b_3:
        ; MOVEM save, clobber, restore
        moveq #1,d0
        moveq #2,d1
        moveq #3,d2
        move.l #0x40404040,a3
        movem.l d0-d2/a3,-(sp)
        moveq #0,d0
        moveq #0,d1
        moveq #0,d2
        sub.l a3,a3
        movem.l (sp)+,d0-d2/a3
        add.l d1,d0
        add.l d2,d0
        add.l a3,d0
        cmpi.l #0x40404046,d0
        bne b_4
        bset #3,d7
    b_4:
        ; MOVEP.L writes every other byte; read back with byte loads
        move.l #0xa1b2c3d4,d0
        lea g_buf,a1
        clr.l (a1)
        clr.l 4(a1)
        movep.l d0,0(a1)
        move.b (a1),d1
        move.b 6(a1),d2
        cmpi.b #0xa1,d1
        bne b_5
        cmpi.b #0xd4,d2
        bne b_5
        movep.l 0(a1),d3
        cmp.l d0,d3
        bne b_5
        bset #4,d7
    b_5:
        ; PEA and LEA
        pea 0x1234.w
        move.l (sp)+,d0
        lea -2(a0),a4
        move.l a4,d1
        sub.l a0,d1
        cmpi.l #0x1234,d0
        bne b_6
        cmpi.l #-2,d1
        bne b_6
        bset #5,d7
    b_6:
        ; absolute short and long addressing
        move.w #0x5a5a,0x7ff0.w
        move.w 0x7ff0,d0
        move.l #g_buf,a1
        move.l #0x0badcafe,g_buf
        move.l (a1),d1
        cmpi.w #0x5a5a,d0
        bne b_7
        cmpi.l #0x0badcafe,d1
        bne b_7
        bset #6,d7
    b_7:
        ; EXG and CMPM over two byte strings
        moveq #5,d0
        move.l #9,a1
        exg d0,a1
        cmpi.l #9,d0
        bne b_8
        lea b_s1(pc),a1
        lea b_s2(pc),a2
        cmpm.b (a1)+,(a2)+
        bne b_8
        cmpm.b (a1)+,(a2)+
        beq b_8
        bset #7,d7
        bra.s b_8
    b_s1:
        dc.b "ab"
    b_s2:
        dc.b "ax"
    b_8:
        move.l d7,g_result
    }
#endif
    return result;
}
