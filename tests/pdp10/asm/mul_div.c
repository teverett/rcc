// PDP-10 IMUL, MUL, IDIV, DIV in all four modes. MUL leaves a double-length product in
// AC,AC+1 (low word's sign bit equal to the high word's); IDIV leaves the quotient in AC
// and the remainder (sign of the dividend) in AC+1; DIV divides the double-length AC,AC+1.
// EXPECT_WORDS: 220040000003
// EXPECT_WORDS: 224040000003
// EXPECT_WORDS: 230040000003
// EXPECT_WORDS: 220040000003
// EXPECT_WORDS: 224040000003
// EXPECT_WORDS: 230040000003
// EXPECT_WORDS: 220040000003
// EXPECT_WORDS: 224040000003
// EXPECT_WORDS: 230040000003
// EXPECT_WORDS: 221040000003
// EXPECT_WORDS: 222040000003
// EXPECT_WORDS: 223040000003
// EXPECT_WORDS: 225040000003
// EXPECT_WORDS: 226040000003
// EXPECT_WORDS: 227040000003
// EXPECT_WORDS: 231040000007
// EXPECT_WORDS: 232040000003
// EXPECT_WORDS: 233040000003
// EXPECT_WORDS: 234040000003
// EXPECT_WORDS: 235040000007
// EXPECT_WORDS: 236040000003
// EXPECT_WORDS: 237040000003
// EXPECT_AC: AC1 000000000000
unsigned in[47] = {02322, 01067, 02322, 0, 01067, 02322, 01067, 0777777775456, 01067, 0777777775456, 0, 01067, 0777777775456, 01067, 0777777777771, 0777777777767, 0777777777771, 0, 0777777777767, 0777777777771, 0777777777767, 0144, 0144, 07, 0144, 07, 0144, 0144, 07, 0144, 07, 0144, 0144, 07, 0144, 07, 01, 05, 01000, 0, 0144, 0, 0144, 07, 0, 0144, 07};
unsigned out[43];
unsigned want[43] = {02526436, 0, 02526436, 02, 0144, 0777775251342, 0777777777777, 0777775251342, 0777777777776, 0777777777634, 077, 0, 077, 0, 0777777777771, 0454, 0144, 01274, 01274, 01274, 0, 0454, 0144, 0, 0, 01274, 0, 016, 02, 0144, 016, 016, 02, 016, 0400000000, 05, 016, 02, 0, 016, 016, 02, 016};
int main() {
    int i;
#if defined(__PDP10__)
    asm {
        move 01,g_in+0
        move 03,g_in+1
        imul 01,03
        movem 01,g_out+0
        move 01,g_in+2
        move 02,g_in+3
        move 03,g_in+4
        mul 01,03
        movem 01,g_out+1
        movem 02,g_out+2
        move 01,g_in+5
        move 03,g_in+6
        idiv 01,03
        movem 01,g_out+3
        movem 02,g_out+4
        move 01,g_in+7
        move 03,g_in+8
        imul 01,03
        movem 01,g_out+5
        move 01,g_in+9
        move 02,g_in+10
        move 03,g_in+11
        mul 01,03
        movem 01,g_out+6
        movem 02,g_out+7
        move 01,g_in+12
        move 03,g_in+13
        idiv 01,03
        movem 01,g_out+8
        movem 02,g_out+9
        move 01,g_in+14
        move 03,g_in+15
        imul 01,03
        movem 01,g_out+10
        move 01,g_in+16
        move 02,g_in+17
        move 03,g_in+18
        mul 01,03
        movem 01,g_out+11
        movem 02,g_out+12
        move 01,g_in+19
        move 03,g_in+20
        idiv 01,03
        movem 01,g_out+13
        movem 02,g_out+14
        move 01,g_in+21
        imuli 01,03
        movem 01,g_out+15
        move 01,g_in+22
        move 03,g_in+23
        imulm 01,03
        movem 01,g_out+16
        movem 03,g_out+17
        move 01,g_in+24
        move 03,g_in+25
        imulb 01,03
        movem 01,g_out+18
        movem 03,g_out+19
        move 01,g_in+26
        muli 01,03
        movem 01,g_out+20
        movem 02,g_out+21
        move 01,g_in+27
        move 03,g_in+28
        mulm 01,03
        movem 01,g_out+22
        movem 03,g_out+23
        move 01,g_in+29
        move 03,g_in+30
        mulb 01,03
        movem 01,g_out+24
        movem 02,g_out+25
        movem 03,g_out+26
        move 01,g_in+31
        idivi 01,07
        movem 01,g_out+27
        movem 02,g_out+28
        move 01,g_in+32
        move 03,g_in+33
        idivm 01,03
        movem 01,g_out+29
        movem 03,g_out+30
        move 01,g_in+34
        move 03,g_in+35
        idivb 01,03
        movem 01,g_out+31
        movem 02,g_out+32
        movem 03,g_out+33
        move 01,g_in+36
        move 02,g_in+37
        move 03,g_in+38
        div 01,03
        movem 01,g_out+34
        movem 02,g_out+35
        move 01,g_in+39
        move 02,g_in+40
        divi 01,07
        movem 01,g_out+36
        movem 02,g_out+37
        move 01,g_in+41
        move 02,g_in+42
        move 03,g_in+43
        divm 01,03
        movem 01,g_out+38
        movem 03,g_out+39
        move 01,g_in+44
        move 02,g_in+45
        move 03,g_in+46
        divb 01,03
        movem 01,g_out+40
        movem 02,g_out+41
        movem 03,g_out+42
    }
#endif
    for (i = 0; i < 43; i++) {
        if (out[i] != want[i]) return i + 1;
    }
    return 0;
}
