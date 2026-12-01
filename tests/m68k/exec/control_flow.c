// EXPECT: 127
// Branches, subroutine calls, a PC-relative jump table, Scc, DBcc and non-trapping CHK/TRAPV on
// a real 68000 core: each check that holds sets one bit of the result.
int result;
int main() {
#if defined(__68000__) && !defined(__MC68328__)
    asm {
        moveq #0,d7
        ; BSR/RTS and JSR (An) to local subroutines
        moveq #0,d0
        bsr c_add5
        lea c_add5,a2
        jsr (a2)
        jsr c_add5(pc)
        cmpi.l #15,d0
        bne c_1
        bset #0,d7
        bra c_1
    c_add5:
        addq.l #5,d0
        rts
    c_1:
        ; jump table through d8(PC,Xn)
        moveq #2,d1
        add.w d1,d1
        move.w c_jt(pc,d1.w),d1
        jmp c_jt(pc,d1.w)
    c_jt:
        dc.w c_case0-c_jt,c_case1-c_jt,c_case2-c_jt
    c_case0:
        moveq #10,d0
        bra.s c_jdone
    c_case1:
        moveq #20,d0
        bra.s c_jdone
    c_case2:
        moveq #30,d0
    c_jdone:
        cmpi.l #30,d0
        bne c_2
        bset #1,d7
    c_2:
        ; Scc: signed and unsigned conditions
        moveq #-1,d0
        moveq #1,d1
        cmp.l d1,d0
        slt d2
        shi d3
        seq d4
        cmpi.b #0xff,d2
        bne c_3
        cmpi.b #0xff,d3
        bne c_3
        tst.b d4
        bne c_3
        bset #2,d7
    c_3:
        ; DBEQ: scan for the first zero word
        lea c_words(pc),a1
        moveq #9,d1
    c_scan:
        tst.w (a1)+
        dbeq d1,c_scan
        move.l a1,d0
        lea c_words(pc),a2
        sub.l a2,d0
        cmpi.l #6,d0
        bne c_4
        bset #3,d7
        bra.s c_4
    c_words:
        dc.w 3,4,0,5
    c_4:
        ; CHK in bounds and TRAPV with V clear must not trap
        moveq #5,d0
        chk #10,d0
        move #0,ccr
        trapv
        bset #4,d7
        ; LINK/UNLK on a spare frame register
        move.l sp,d5
        link a5,#-8
        move.l #77,-4(a5)
        move.l -4(a5),d0
        unlk a5
        cmp.l sp,d5
        bne c_5
        cmpi.l #77,d0
        bne c_5
        bset #5,d7
    c_5:
        ; MOVE to CCR / from SR and the CCR logical immediates
        move #0x1f,ccr
        andi #0x04,ccr
        ori #0x01,ccr
        eori #0x05,ccr
        move sr,d0
        andi.w #0x1f,d0
        cmpi.w #0x00,d0
        bne c_6
        bset #6,d7
    c_6:
        move.l d7,g_result
    }
#endif
    return result;
}
