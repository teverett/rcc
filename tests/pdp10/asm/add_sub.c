// PDP-10 ADD and SUB in all four modes (AC, immediate, memory, both), wrapping at 36 bits.
// EXPECT_WORDS: 270040000003
// EXPECT_WORDS: 271040000777
// EXPECT_WORDS: 272040000003
// EXPECT_WORDS: 273040000003
// EXPECT_WORDS: 274040000003
// EXPECT_WORDS: 275040000777
// EXPECT_WORDS: 276040000003
// EXPECT_WORDS: 277040000003
// EXPECT_WORDS: 270040000003
// EXPECT_WORDS: 274040000003
// EXPECT_AC: AC1 000000000000
unsigned in[18] = {0377777777770, 020, 0377777777770, 0377777777770, 020, 0377777777770, 020, 0377777777770, 020, 0377777777770, 0377777777770, 020, 0377777777770, 020, 0777777777773, 07, 05, 07};
unsigned out[16];
unsigned want[16] = {0400000000010, 020, 0400000000767, 0377777777770, 0400000000010, 0400000000010, 0400000000010, 0377777777750, 020, 0377777776771, 0377777777770, 0377777777750, 0377777777750, 0377777777750, 02, 0777777777776};
int main() {
    int i;
#if defined(__PDP10__)
    asm {
        move 01,g_in+0
        move 03,g_in+1
        add 01,03
        movem 01,g_out+0
        movem 03,g_out+1
        move 01,g_in+2
        addi 01,0777
        movem 01,g_out+2
        move 01,g_in+3
        move 03,g_in+4
        addm 01,03
        movem 01,g_out+3
        movem 03,g_out+4
        move 01,g_in+5
        move 03,g_in+6
        addb 01,03
        movem 01,g_out+5
        movem 03,g_out+6
        move 01,g_in+7
        move 03,g_in+8
        sub 01,03
        movem 01,g_out+7
        movem 03,g_out+8
        move 01,g_in+9
        subi 01,0777
        movem 01,g_out+9
        move 01,g_in+10
        move 03,g_in+11
        subm 01,03
        movem 01,g_out+10
        movem 03,g_out+11
        move 01,g_in+12
        move 03,g_in+13
        subb 01,03
        movem 01,g_out+12
        movem 03,g_out+13
        move 01,g_in+14
        move 03,g_in+15
        add 01,03
        movem 01,g_out+14
        move 01,g_in+16
        move 03,g_in+17
        sub 01,03
        movem 01,g_out+15
    }
#endif
    for (i = 0; i < 16; i++) {
        if (out[i] != want[i]) return i + 1;
    }
    return 0;
}
