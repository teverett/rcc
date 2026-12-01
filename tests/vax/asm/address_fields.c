// Address instructions MOVAB/MOVAW/MOVAL/MOVAQ/MOVAO (and their F/D/G/H aliases) and
// PUSHAB/PUSHAW/PUSHAL/PUSHAQ/PUSHAO, whose index mode scales by the named size; and the
// variable-length bit field instructions EXTV/EXTZV/INSV/CMPV/CMPZV/FFS/FFC, BBS/BBC,
// BBSS/BBCS/BBSC/BBCC, BBSSI/BBCCI and BLBS/BLBC, on fields in memory and in a register.
// EXPECT_BYTES: 9e 41 66 52
// EXPECT_BYTES: fd 7e 41 66 ef
// EXPECT_BYTES: ee 04 08 51 53
// EXPECT_BYTES: f0 0f 14 04 64
// EXPECT_BYTES: ea 00 20 51 54
// EXPECT_BYTES: e6 00 ef
// EXPECT_REG: r0 00000000
int out[26];
int want[26] = {1, 2, 4, 8, 16, 4, 8, 16, 2, 0x23,
                -2, 0xF, 0x00F00012, 4, 8, 31, 31, 4,
                3, 3, 0xF, 1, 5, 3, 0, 2};
int field;
int bits;
int main() {
    int i;
#if defined(__VAX__)
    asm {
        ; MOVAx and PUSHAx: base 0 in r1, index 1 in r1 scaled by the operand size
        clrl r1
        movl #1,r1
        movl #0,r6
        movab (r6)[r1],r2
        movl r2,g_out
        movaw (r6)[r1],g_out+4
        moval (r6)[r1],g_out+8
        movaq (r6)[r1],g_out+12
        movao (r6)[r1],g_out+16
        movaf (r6)[r1],g_out+20
        movad (r6)[r1],g_out+24
        movah (r6)[r1],g_out+28
        pushaw (r6)[r1]
        movl (sp)+,g_out+32
        moval g_field,r1
        pushab 3(r1)
        movl (sp)+,r2
        subl2 r1,r2
        pushal (r1)
        pushaq (r1)
        pushao (r1)
        addl2 #12,sp
        addl3 #0x20,r2,g_out+36
        ; EXTV of bits 4-11 of 0xFE5 (0xFE) sign-extends to -2; EXTZV of bits 8-11 is 0xF
        movl #0xFE5,r1
        extv #4,#8,r1,r3
        movl r3,g_out+40
        extzv #8,#4,r1,g_out+44
        ; INSV into memory: 0x12 at bit 0 width 8, then 0xF at bit 20 width 4
        clrl g_field
        moval g_field,r4
        insv #0x12,#0,#8,(r4)
        insv #15,#20,#4,(r4)
        movl g_field,g_out+48
        ; CMPV/CMPZV set the condition codes like CMPL (field minus source)
        movl #0xF0,r1
        cmpzv #4,#4,r1,#15
        movpsl r2
        bicl3 #-16,r2,g_out+52
        cmpv #4,#4,r1,#0
        movpsl r2
        bicl3 #-16,r2,g_out+56
        ; FFS/FFC: the first set bit of 0x80000000 and the first clear bit of 0x7FFFFFFF are both
        ; bit 31; FFS of an all-zero field sets Z
        movl #0x80000000,r1
        ffs #0,#32,r1,r4
        movl r4,g_out+60
        movl #0x7FFFFFFF,r1
        ffc #0,#32,r1,g_out+64
        clrl r5
        ffs #0,#32,r5,r4
        movpsl r2
        bicl3 #-5,r2,g_out+68
        ; BBS/BBC on memory bits; BBSS/BBCS/BBSC/BBCC test then set/clear
        movl #5,g_bits
        clrl r3
        bbs #2,g_bits,bb1
        brb bb1x
    bb1: incl r3
    bb1x:
        bbc #1,g_bits,bb2
        brb bb2x
    bb2: addl2 #2,r3
    bb2x:
        movl r3,g_out+72
        clrl r3
        bbss #1,g_bits,bb3
        incl r3
    bb3:
        bbcs #3,g_bits,bb4
        brb bb4x
    bb4: addl2 #2,r3
    bb4x:
        movl r3,g_out+76
        movl g_bits,g_out+80
        clrl r3
        bbsc #3,g_bits,bb5
        brb bb5x
    bb5: incl r3
    bb5x:
        bbcc #1,g_bits,bb6
        brb bb6x
    bb6: addl2 #2,r3
    bb6x:
        movl r3,g_out+84
        movl g_bits,g_out+88
        ; BBSSI/BBCCI (interlocked) and BLBS/BLBC
        clrl g_bits
        clrl r3
        bbssi #0,g_bits,bb7
        incl r3
    bb7:
        bbcci #0,g_bits,bb8
        addl2 #2,r3
    bb8:
        movl r3,g_out+92
        movl g_bits,g_out+96
        clrl r3
        movl #3,r1
        blbs r1,bl1
        brb bl1x
    bl1: incl r3
    bl1x:
        blbc #2,bl2
        brb bl2x
    bl2: incl r3
    bl2x:
        movl r3,g_out+100
    }
#endif
    for (i = 0; i < 26; i++) {
        if (out[i] != want[i]) return i + 1;
    }
    return 0;
}
