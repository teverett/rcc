// PDP-10 ASH, ROT, LSH, ASHC, ROTC, LSHC (E is the signed count) and JFFO.
// EXPECT_WORDS: 240040000003
// EXPECT_WORDS: 242040000003
// EXPECT_WORDS: 241040000003
// EXPECT_WORDS: 240040777775
// EXPECT_WORDS: 242040777775
// EXPECT_WORDS: 241040777775
// EXPECT_WORDS: 240040000000
// EXPECT_WORDS: 242040000000
// EXPECT_WORDS: 241040000000
// EXPECT_WORDS: 242045000000
// EXPECT_WORDS: 246040000005
// EXPECT_WORDS: 245040000005
// EXPECT_WORDS: 244040000005
// EXPECT_WORDS: 246040777773
// EXPECT_WORDS: 245040777773
// EXPECT_WORDS: 244040777773
// EXPECT_AC: AC1 000000000000
unsigned in[27] = {0400000000123, 0400000000123, 0400000000123, 0400000000123, 0400000000123, 0400000000123, 0400000000123, 0400000000123, 0400000000123, 0777777777774, 0400000000123, 077, 0700000000001, 077, 0700000000001, 077, 0700000000001, 077, 0700000000001, 077, 0700000000001, 077, 0700000000001, 040000000, 0143, 0, 0143};
unsigned out[26];
unsigned want[26] = {0400000001230, 01230, 01234, 0740000000012, 040000000012, 0340000000012, 0400000000123, 0400000000123, 0400000000123, 020000000005, 03774, 040, 03774, 040, 03770, 040, 01, 0776000000000, 020000000001, 0776000000000, 01, 0376000000000, 0, 014, 0777777777777, 0};
int main() {
    int i;
#if defined(__PDP10__)
    asm {
        move 01,g_in+0
        ash 01,03
        movem 01,g_out+0
        move 01,g_in+1
        lsh 01,03
        movem 01,g_out+1
        move 01,g_in+2
        rot 01,03
        movem 01,g_out+2
        move 01,g_in+3
        ash 01,-03
        movem 01,g_out+3
        move 01,g_in+4
        lsh 01,-03
        movem 01,g_out+4
        move 01,g_in+5
        rot 01,-03
        movem 01,g_out+5
        move 01,g_in+6
        ash 01,0
        movem 01,g_out+6
        move 01,g_in+7
        lsh 01,0
        movem 01,g_out+7
        move 01,g_in+8
        rot 01,0
        movem 01,g_out+8
        move 05,g_in+9
        move 01,g_in+10
        lsh 01,0(05)
        movem 01,g_out+9
        move 01,g_in+11
        move 02,g_in+12
        lshc 01,05
        movem 01,g_out+10
        movem 02,g_out+11
        move 01,g_in+13
        move 02,g_in+14
        rotc 01,05
        movem 01,g_out+12
        movem 02,g_out+13
        move 01,g_in+15
        move 02,g_in+16
        ashc 01,05
        movem 01,g_out+14
        movem 02,g_out+15
        move 01,g_in+17
        move 02,g_in+18
        lshc 01,-05
        movem 01,g_out+16
        movem 02,g_out+17
        move 01,g_in+19
        move 02,g_in+20
        rotc 01,-05
        movem 01,g_out+18
        movem 02,g_out+19
        move 01,g_in+21
        move 02,g_in+22
        ashc 01,-05
        movem 01,g_out+20
        movem 02,g_out+21
        move 01,g_in+23
        move 02,g_in+24
        setzm g_out+22
        jffo 1,shift_1
        setom g_out+22
shift_1:
        movem 02,g_out+23
        move 01,g_in+25
        move 02,g_in+26
        setzm g_out+24
        jffo 1,shift_2
        setom g_out+24
shift_2:
        movem 02,g_out+25
    }
#endif
    for (i = 0; i < 26; i++) {
        if (out[i] != want[i]) return i + 1;
    }
    return 0;
}
