// EXPECT: 63
// Bit operations, shifts and rotates (register, immediate-count and memory forms) and TAS on a
// real 68000 core: each check that holds sets one bit of the result.
int buf[2];
int result;
int main() {
#if defined(__68000__) && !defined(__MC68328__)
    asm {
        moveq #0,d7
        ; BSET/BCLR/BCHG/BTST on a data register (bit number mod 32)
        moveq #0,d0
        bset #31,d0
        moveq #3,d1
        bset d1,d0
        bchg #0,d0
        bclr #3,d0
        btst #31,d0
        beq d_1
        cmpi.l #0x80000001,d0
        bne d_1
        bset #0,d7
    d_1:
        ; bit operations on a memory byte
        lea g_buf,a1
        clr.l (a1)
        bset #7,(a1)
        bset #0,1(a1)
        moveq #1,d2
        bchg d2,1(a1)
        btst #1,1(a1)
        beq d_2
        move.w (a1),d0
        cmpi.w #0x8003,d0
        bne d_2
        bset #1,d7
    d_2:
        ; shifts: ASR keeps the sign, LSR doesn't, ASL sets V on a sign change
        move.l #0x80000000,d0
        move.l d0,d1
        asr.l #4,d0
        lsr.l #4,d1
        cmpi.l #0xf8000000,d0
        bne d_3
        cmpi.l #0x08000000,d1
        bne d_3
        move.l #0x40000000,d2
        asl.l #1,d2
        bvc d_3
        bset #2,d7
    d_3:
        ; rotates, including ROXL through X and a register count
        move.l #0x80000001,d0
        rol.l #1,d0
        cmpi.l #3,d0
        bne d_4
        moveq #8,d1
        move.w #0x1234,d2
        ror.w d1,d2
        cmpi.w #0x3412,d2
        bne d_4
        move #0x10,ccr
        moveq #0,d3
        roxl.l #1,d3
        cmpi.l #1,d3
        bne d_4
        bset #3,d7
    d_4:
        ; memory shifts (word, by one)
        lea g_buf,a1
        move.w #0x4001,(a1)
        lsl.w (a1)
        asr.w (a1)
        move.w (a1),d0
        cmpi.w #0xc001,d0
        bne d_5
        bset #4,d7
    d_5:
        ; TAS sets bit 7 and tests the old value
        lea g_buf,a1
        clr.b (a1)
        tas (a1)
        bne d_6
        move.b (a1),d0
        cmpi.b #0x80,d0
        bne d_6
        bset #5,d7
    d_6:
        move.l d7,g_result
    }
#endif
    return result;
}
