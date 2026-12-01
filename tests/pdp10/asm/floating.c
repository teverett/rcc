// PDP-10 single and double precision floating point (FAD, FSB, FMP, FDV in every mode but
// the KA10/KI10 long modes, FSC, FIX, FIXR, FLTR, DFAD, DFSB, DFMP, DFDV), double
// integer arithmetic (DADD, DSUB, DMUL, DDIV), DMOVE/DMOVN/DMOVEM/DMOVNM and ADJSP.
// EXPECT_WORDS: 140040000003
// EXPECT_WORDS: 142040000003
// EXPECT_WORDS: 143040000003
// EXPECT_WORDS: 144040000003
// EXPECT_WORDS: 146040000003
// EXPECT_WORDS: 147040000003
// EXPECT_WORDS: 145040202400
// EXPECT_WORDS: 150040000003
// EXPECT_WORDS: 152040000003
// EXPECT_WORDS: 153040000003
// EXPECT_WORDS: 154040000003
// EXPECT_WORDS: 156040000003
// EXPECT_WORDS: 157040000003
// EXPECT_WORDS: 155040201400
// EXPECT_WORDS: 160040000003
// EXPECT_WORDS: 162040000003
// EXPECT_WORDS: 163040000003
// EXPECT_WORDS: 164040000003
// EXPECT_WORDS: 166040000003
// EXPECT_WORDS: 167040000003
// EXPECT_WORDS: 165040202600
// EXPECT_WORDS: 170040000003
// EXPECT_WORDS: 172040000003
// EXPECT_WORDS: 173040000003
// EXPECT_WORDS: 174040000003
// EXPECT_WORDS: 176040000003
// EXPECT_WORDS: 177040000003
// EXPECT_WORDS: 175040202400
// EXPECT_WORDS: 132040000002
// EXPECT_WORDS: 132040777777
// EXPECT_WORDS: 122040000003
// EXPECT_WORDS: 126040000003
// EXPECT_WORDS: 122040000003
// EXPECT_WORDS: 127040000003
// EXPECT_WORDS: 110040000003
// EXPECT_WORDS: 111040000003
// EXPECT_WORDS: 112040000003
// EXPECT_WORDS: 113040000003
// EXPECT_WORDS: 114040000003
// EXPECT_WORDS: 115040000003
// EXPECT_WORDS: 114040000003
// EXPECT_WORDS: 116040000005
// EXPECT_WORDS: 117040000005
// EXPECT_WORDS: 120040000003
// EXPECT_WORDS: 121040000003
// EXPECT_WORDS: 124040000003
// EXPECT_WORDS: 125040000003
// EXPECT_WORDS: 105240000003
// EXPECT_WORDS: 105240777776
// EXPECT_AC: AC1 000000000000
unsigned in[106] = {0201400000000, 0202400000000, 0201400000000, 0202400000000, 0201400000000, 0202400000000, 0201400000000, 0202400000000, 0201400000000, 0202400000000, 0201400000000, 0202400000000, 0201400000000, 0202600000000, 0201400000000, 0202600000000, 0201400000000, 0202600000000, 0201400000000, 0202600000000, 0201400000000, 0202600000000, 0201400000000, 0202600000000, 0201400000000, 0202600000000, 0202400000000, 0202600000000, 0202400000000, 0202600000000, 0202400000000, 0202600000000, 0202400000000, 0202600000000, 0202400000000, 0202600000000, 0202400000000, 0202600000000, 0202400000000, 0203600000000, 0202400000000, 0203600000000, 0202400000000, 0203600000000, 0202400000000, 0203600000000, 0202400000000, 0203600000000, 0202400000000, 0203600000000, 0202400000000, 0203600000000, 0201400000000, 0201400000000, 0202700000000, 0202700000000, 0575100000000, 05, 0201400000000, 0, 0202400000000, 0, 0202600000000, 0, 0201400000000, 0, 0202400000000, 0, 0202600000000, 0, 0203600000000, 0, 0202400000000, 0, 0, 05, 0, 07, 0, 014, 0, 05, 01, 0, 0, 02, 0, 03, 0, 04, 0, 0, 0, 0144, 0, 07, 0201400000000, 0123, 0201400000000, 0, 0202400000000, 0321, 0202400000000, 0, 0100, 03000103};
unsigned out[90];
unsigned want[90] = {0202600000000, 0202400000000, 0201400000000, 0202600000000, 0202600000000, 0202600000000, 0202600000000, 0202400000000, 0201400000000, 0202600000000, 0202600000000, 0202600000000, 0202600000000, 0202400000000, 0201400000000, 0202600000000, 0202400000000, 0202400000000, 0202400000000, 0202400000000, 0201400000000, 0202600000000, 0202400000000, 0202400000000, 0202400000000, 0202400000000, 0203600000000, 0202600000000, 0202400000000, 0203600000000, 0203600000000, 0203600000000, 0203600000000, 0202600000000, 0202400000000, 0203600000000, 0203600000000, 0203600000000, 0203600000000, 0202600000000, 0202400000000, 0203600000000, 0202600000000, 0202600000000, 0202600000000, 0202600000000, 0202400000000, 0203600000000, 0202600000000, 0202600000000, 0202600000000, 0202600000000, 0203400000000, 0200400000000, 03, 04, 0777777777775, 0203500000000, 0202600000000, 0, 0202400000000, 0, 0203600000000, 0, 0202600000000, 0, 0, 014, 0, 07, 01, 02, 0, 0, 0, 014, 0, 016, 0, 02, 0201400000000, 0123, 0576400000000, 0, 0202400000000, 0321, 0575400000000, 0, 03000103, 01000101};
int main() {
    int i;
#if defined(__PDP10__)
    asm {
        move 01,g_in+0
        move 03,g_in+1
        fad 01,03
        movem 01,g_out+0
        movem 03,g_out+1
        move 01,g_in+2
        move 03,g_in+3
        fadm 01,03
        movem 01,g_out+2
        movem 03,g_out+3
        move 01,g_in+4
        move 03,g_in+5
        fadb 01,03
        movem 01,g_out+4
        movem 03,g_out+5
        move 01,g_in+6
        move 03,g_in+7
        fadr 01,03
        movem 01,g_out+6
        movem 03,g_out+7
        move 01,g_in+8
        move 03,g_in+9
        fadrm 01,03
        movem 01,g_out+8
        movem 03,g_out+9
        move 01,g_in+10
        move 03,g_in+11
        fadrb 01,03
        movem 01,g_out+10
        movem 03,g_out+11
        move 01,g_in+12
        fadri 01,0202400
        movem 01,g_out+12
        move 01,g_in+13
        move 03,g_in+14
        fsb 01,03
        movem 01,g_out+13
        movem 03,g_out+14
        move 01,g_in+15
        move 03,g_in+16
        fsbm 01,03
        movem 01,g_out+15
        movem 03,g_out+16
        move 01,g_in+17
        move 03,g_in+18
        fsbb 01,03
        movem 01,g_out+17
        movem 03,g_out+18
        move 01,g_in+19
        move 03,g_in+20
        fsbr 01,03
        movem 01,g_out+19
        movem 03,g_out+20
        move 01,g_in+21
        move 03,g_in+22
        fsbrm 01,03
        movem 01,g_out+21
        movem 03,g_out+22
        move 01,g_in+23
        move 03,g_in+24
        fsbrb 01,03
        movem 01,g_out+23
        movem 03,g_out+24
        move 01,g_in+25
        fsbri 01,0201400
        movem 01,g_out+25
        move 01,g_in+26
        move 03,g_in+27
        fmp 01,03
        movem 01,g_out+26
        movem 03,g_out+27
        move 01,g_in+28
        move 03,g_in+29
        fmpm 01,03
        movem 01,g_out+28
        movem 03,g_out+29
        move 01,g_in+30
        move 03,g_in+31
        fmpb 01,03
        movem 01,g_out+30
        movem 03,g_out+31
        move 01,g_in+32
        move 03,g_in+33
        fmpr 01,03
        movem 01,g_out+32
        movem 03,g_out+33
        move 01,g_in+34
        move 03,g_in+35
        fmprm 01,03
        movem 01,g_out+34
        movem 03,g_out+35
        move 01,g_in+36
        move 03,g_in+37
        fmprb 01,03
        movem 01,g_out+36
        movem 03,g_out+37
        move 01,g_in+38
        fmpri 01,0202600
        movem 01,g_out+38
        move 01,g_in+39
        move 03,g_in+40
        fdv 01,03
        movem 01,g_out+39
        movem 03,g_out+40
        move 01,g_in+41
        move 03,g_in+42
        fdvm 01,03
        movem 01,g_out+41
        movem 03,g_out+42
        move 01,g_in+43
        move 03,g_in+44
        fdvb 01,03
        movem 01,g_out+43
        movem 03,g_out+44
        move 01,g_in+45
        move 03,g_in+46
        fdvr 01,03
        movem 01,g_out+45
        movem 03,g_out+46
        move 01,g_in+47
        move 03,g_in+48
        fdvrm 01,03
        movem 01,g_out+47
        movem 03,g_out+48
        move 01,g_in+49
        move 03,g_in+50
        fdvrb 01,03
        movem 01,g_out+49
        movem 03,g_out+50
        move 01,g_in+51
        fdvri 01,0202400
        movem 01,g_out+51
        move 01,g_in+52
        fsc 01,02
        movem 01,g_out+52
        move 01,g_in+53
        fsc 01,-01
        movem 01,g_out+53
        move 03,g_in+54
        fix 01,03
        movem 01,g_out+54
        move 03,g_in+55
        fixr 01,03
        movem 01,g_out+55
        move 03,g_in+56
        fix 01,03
        movem 01,g_out+56
        move 03,g_in+57
        fltr 01,03
        movem 01,g_out+57
        move 01,g_in+58
        move 02,g_in+59
        move 03,g_in+60
        move 04,g_in+61
        dfad 01,03
        movem 01,g_out+58
        movem 02,g_out+59
        move 01,g_in+62
        move 02,g_in+63
        move 03,g_in+64
        move 04,g_in+65
        dfsb 01,03
        movem 01,g_out+60
        movem 02,g_out+61
        move 01,g_in+66
        move 02,g_in+67
        move 03,g_in+68
        move 04,g_in+69
        dfmp 01,03
        movem 01,g_out+62
        movem 02,g_out+63
        move 01,g_in+70
        move 02,g_in+71
        move 03,g_in+72
        move 04,g_in+73
        dfdv 01,03
        movem 01,g_out+64
        movem 02,g_out+65
        move 01,g_in+74
        move 02,g_in+75
        move 03,g_in+76
        move 04,g_in+77
        dadd 01,03
        movem 01,g_out+66
        movem 02,g_out+67
        move 01,g_in+78
        move 02,g_in+79
        move 03,g_in+80
        move 04,g_in+81
        dsub 01,03
        movem 01,g_out+68
        movem 02,g_out+69
        move 01,g_in+82
        move 02,g_in+83
        move 03,g_in+84
        move 04,g_in+85
        dadd 01,03
        movem 01,g_out+70
        movem 02,g_out+71
        move 01,g_in+86
        move 02,g_in+87
        move 05,g_in+88
        move 06,g_in+89
        dmul 01,05
        movem 01,g_out+72
        movem 02,g_out+73
        movem 03,g_out+74
        movem 04,g_out+75
        move 01,g_in+90
        move 02,g_in+91
        move 03,g_in+92
        move 04,g_in+93
        move 05,g_in+94
        move 06,g_in+95
        ddiv 01,05
        movem 01,g_out+76
        movem 02,g_out+77
        movem 03,g_out+78
        movem 04,g_out+79
        move 03,g_in+96
        move 04,g_in+97
        dmove 01,03
        movem 01,g_out+80
        movem 02,g_out+81
        move 03,g_in+98
        move 04,g_in+99
        dmovn 01,03
        movem 01,g_out+82
        movem 02,g_out+83
        move 01,g_in+100
        move 02,g_in+101
        dmovem 01,03
        movem 03,g_out+84
        movem 04,g_out+85
        move 01,g_in+102
        move 02,g_in+103
        dmovnm 01,03
        movem 03,g_out+86
        movem 04,g_out+87
        move 05,g_in+104
        adjsp 05,03
        movem 05,g_out+88
        move 05,g_in+105
        adjsp 05,-02
        movem 05,g_out+89
    }
#endif
    for (i = 0; i < 90; i++) {
        if (out[i] != want[i]) return i + 1;
    }
    return 0;
}
