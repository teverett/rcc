// PDP-10 full word data transmission: MOVE/MOVS/MOVN/MOVM in all four modes, EXCH,
// BLT, run on open-simh's pdp10 (a KS10). Memory operands are accumulators (locations
// 0-17 are the ACs), so E is a plain number.
// EXPECT_WORDS: 200040000003
// EXPECT_WORDS: 201040001234
// EXPECT_WORDS: 202040000003
// EXPECT_WORDS: 203040000003
// EXPECT_WORDS: 203000000003
// EXPECT_WORDS: 204040000003
// EXPECT_WORDS: 205040001234
// EXPECT_WORDS: 206040000003
// EXPECT_WORDS: 207040000003
// EXPECT_WORDS: 207000000003
// EXPECT_WORDS: 210040000003
// EXPECT_WORDS: 211040001234
// EXPECT_WORDS: 212040000003
// EXPECT_WORDS: 213040000003
// EXPECT_WORDS: 213000000003
// EXPECT_WORDS: 214040000003
// EXPECT_WORDS: 215040001234
// EXPECT_WORDS: 216040000003
// EXPECT_WORDS: 217040000003
// EXPECT_WORDS: 217000000003
// EXPECT_WORDS: 250040000003
// EXPECT_WORDS: 251040000011
// EXPECT_AC: AC1 000000000000
unsigned in[42] = {0123456701234, 0707070123456, 0123456701234, 0707070123456, 0123456701234, 0123456701234, 0707070123456, 0123456701234, 0707070123456, 0123456701234, 0707070123456, 0123456701234, 0707070123456, 0123456701234, 0123456701234, 0707070123456, 0123456701234, 0707070123456, 0123456701234, 0707070123456, 0123456701234, 0707070123456, 0123456701234, 0123456701234, 0707070123456, 0123456701234, 0707070123456, 0123456701234, 0707070123456, 0123456701234, 0707070123456, 0123456701234, 0123456701234, 0707070123456, 0123456701234, 0707070123456, 0123456701234, 0707070123456, 013, 026, 041, 04000007};
unsigned out[41];
unsigned want[41] = {0707070123456, 0707070123456, 01234, 0707070123456, 0707070123456, 0707070123456, 0707070123456, 0123456701234, 0707070123456, 0123456707070, 0707070123456, 01234000000, 0707070123456, 0123456707070, 0123456707070, 0123456707070, 0123456701234, 0123456707070, 070707654322, 0707070123456, 0777777776544, 0707070123456, 070707654322, 070707654322, 070707654322, 0123456701234, 070707654322, 070707654322, 0707070123456, 01234, 0707070123456, 070707654322, 070707654322, 070707654322, 0123456701234, 070707654322, 0707070123456, 0123456701234, 013, 026, 041};
int main() {
    int i;
#if defined(__PDP10__)
    asm {
        move 01,g_in+0
        move 03,g_in+1
        move 01,03
        movem 01,g_out+0
        movem 03,g_out+1
        move 01,g_in+2
        movei 01,01234
        movem 01,g_out+2
        move 01,g_in+3
        move 03,g_in+4
        movem 01,03
        movem 01,g_out+3
        movem 03,g_out+4
        move 01,g_in+5
        move 03,g_in+6
        moves 01,03
        movem 01,g_out+5
        movem 03,g_out+6
        move 0,g_in+7
        move 03,g_in+8
        moves 0,03
        movem 0,g_out+7
        movem 03,g_out+8
        move 01,g_in+9
        move 03,g_in+10
        movs 01,03
        movem 01,g_out+9
        movem 03,g_out+10
        move 01,g_in+11
        movsi 01,01234
        movem 01,g_out+11
        move 01,g_in+12
        move 03,g_in+13
        movsm 01,03
        movem 01,g_out+12
        movem 03,g_out+13
        move 01,g_in+14
        move 03,g_in+15
        movss 01,03
        movem 01,g_out+14
        movem 03,g_out+15
        move 0,g_in+16
        move 03,g_in+17
        movss 0,03
        movem 0,g_out+16
        movem 03,g_out+17
        move 01,g_in+18
        move 03,g_in+19
        movn 01,03
        movem 01,g_out+18
        movem 03,g_out+19
        move 01,g_in+20
        movni 01,01234
        movem 01,g_out+20
        move 01,g_in+21
        move 03,g_in+22
        movnm 01,03
        movem 01,g_out+21
        movem 03,g_out+22
        move 01,g_in+23
        move 03,g_in+24
        movns 01,03
        movem 01,g_out+23
        movem 03,g_out+24
        move 0,g_in+25
        move 03,g_in+26
        movns 0,03
        movem 0,g_out+25
        movem 03,g_out+26
        move 01,g_in+27
        move 03,g_in+28
        movm 01,03
        movem 01,g_out+27
        movem 03,g_out+28
        move 01,g_in+29
        movmi 01,01234
        movem 01,g_out+29
        move 01,g_in+30
        move 03,g_in+31
        movmm 01,03
        movem 01,g_out+30
        movem 03,g_out+31
        move 01,g_in+32
        move 03,g_in+33
        movms 01,03
        movem 01,g_out+32
        movem 03,g_out+33
        move 0,g_in+34
        move 03,g_in+35
        movms 0,03
        movem 0,g_out+34
        movem 03,g_out+35
        move 01,g_in+36
        move 03,g_in+37
        exch 01,03
        movem 01,g_out+36
        movem 03,g_out+37
        move 04,g_in+38
        move 05,g_in+39
        move 06,g_in+40
        move 01,g_in+41
        blt 01,011
        movem 07,g_out+38
        movem 010,g_out+39
        movem 011,g_out+40
    }
#endif
    for (i = 0; i < 41; i++) {
        if (out[i] != want[i]) return i + 1;
    }
    return 0;
}
