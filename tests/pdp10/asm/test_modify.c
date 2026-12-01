// PDP-10 logical test instructions T(R,L,D,S)(N,Z,C,O)(-,E,A,N): every mask source,
// modification and skip condition; the skip is judged on the AC before modification.
// EXPECT_WORDS: 600040000020
// EXPECT_WORDS: 600040000200
// EXPECT_WORDS: 602040000020
// EXPECT_WORDS: 602040000200
// EXPECT_WORDS: 604040000020
// EXPECT_WORDS: 604040000200
// EXPECT_WORDS: 606040000020
// EXPECT_WORDS: 606040000200
// EXPECT_WORDS: 601040000100
// EXPECT_WORDS: 601040000200
// EXPECT_WORDS: 603040000100
// EXPECT_WORDS: 603040000200
// EXPECT_WORDS: 605040000100
// EXPECT_WORDS: 605040000200
// EXPECT_WORDS: 607040000100
// EXPECT_WORDS: 607040000200
// EXPECT_WORDS: 610040000003
// EXPECT_WORDS: 610040000003
// EXPECT_WORDS: 612040000003
// EXPECT_WORDS: 612040000003
// EXPECT_WORDS: 614040000003
// EXPECT_WORDS: 614040000003
// EXPECT_WORDS: 616040000003
// EXPECT_WORDS: 616040000003
// EXPECT_WORDS: 611040000003
// EXPECT_WORDS: 611040000003
// EXPECT_WORDS: 613040000003
// EXPECT_WORDS: 613040000003
// EXPECT_WORDS: 615040000003
// EXPECT_WORDS: 615040000003
// EXPECT_WORDS: 617040000003
// EXPECT_WORDS: 617040000003
// EXPECT_WORDS: 620040000020
// EXPECT_WORDS: 620040000200
// EXPECT_WORDS: 622040000020
// EXPECT_WORDS: 622040000200
// EXPECT_WORDS: 624040000020
// EXPECT_WORDS: 624040000200
// EXPECT_WORDS: 626040000020
// EXPECT_WORDS: 626040000200
// EXPECT_WORDS: 621040000100
// EXPECT_WORDS: 621040000200
// EXPECT_WORDS: 623040000100
// EXPECT_WORDS: 623040000200
// EXPECT_WORDS: 625040000100
// EXPECT_WORDS: 625040000200
// EXPECT_WORDS: 627040000100
// EXPECT_WORDS: 627040000200
// EXPECT_WORDS: 630040000003
// EXPECT_WORDS: 630040000003
// EXPECT_WORDS: 632040000003
// EXPECT_WORDS: 632040000003
// EXPECT_WORDS: 634040000003
// EXPECT_WORDS: 634040000003
// EXPECT_WORDS: 636040000003
// EXPECT_WORDS: 636040000003
// EXPECT_WORDS: 631040000003
// EXPECT_WORDS: 631040000003
// EXPECT_WORDS: 633040000003
// EXPECT_WORDS: 633040000003
// EXPECT_WORDS: 635040000003
// EXPECT_WORDS: 635040000003
// EXPECT_WORDS: 637040000003
// EXPECT_WORDS: 637040000003
// EXPECT_WORDS: 640040000020
// EXPECT_WORDS: 640040000200
// EXPECT_WORDS: 642040000020
// EXPECT_WORDS: 642040000200
// EXPECT_WORDS: 644040000020
// EXPECT_WORDS: 644040000200
// EXPECT_WORDS: 646040000020
// EXPECT_WORDS: 646040000200
// EXPECT_WORDS: 641040000100
// EXPECT_WORDS: 641040000200
// EXPECT_WORDS: 643040000100
// EXPECT_WORDS: 643040000200
// EXPECT_WORDS: 645040000100
// EXPECT_WORDS: 645040000200
// EXPECT_WORDS: 647040000100
// EXPECT_WORDS: 647040000200
// EXPECT_WORDS: 650040000003
// EXPECT_WORDS: 650040000003
// EXPECT_WORDS: 652040000003
// EXPECT_WORDS: 652040000003
// EXPECT_WORDS: 654040000003
// EXPECT_WORDS: 654040000003
// EXPECT_WORDS: 656040000003
// EXPECT_WORDS: 656040000003
// EXPECT_WORDS: 651040000003
// EXPECT_WORDS: 651040000003
// EXPECT_WORDS: 653040000003
// EXPECT_WORDS: 653040000003
// EXPECT_WORDS: 655040000003
// EXPECT_WORDS: 655040000003
// EXPECT_WORDS: 657040000003
// EXPECT_WORDS: 657040000003
// EXPECT_WORDS: 660040000020
// EXPECT_WORDS: 660040000200
// EXPECT_WORDS: 662040000020
// EXPECT_WORDS: 662040000200
// EXPECT_WORDS: 664040000020
// EXPECT_WORDS: 664040000200
// EXPECT_WORDS: 666040000020
// EXPECT_WORDS: 666040000200
// EXPECT_WORDS: 661040000100
// EXPECT_WORDS: 661040000200
// EXPECT_WORDS: 663040000100
// EXPECT_WORDS: 663040000200
// EXPECT_WORDS: 665040000100
// EXPECT_WORDS: 665040000200
// EXPECT_WORDS: 667040000100
// EXPECT_WORDS: 667040000200
// EXPECT_WORDS: 670040000003
// EXPECT_WORDS: 670040000003
// EXPECT_WORDS: 672040000003
// EXPECT_WORDS: 672040000003
// EXPECT_WORDS: 674040000003
// EXPECT_WORDS: 674040000003
// EXPECT_WORDS: 676040000003
// EXPECT_WORDS: 676040000003
// EXPECT_WORDS: 671040000003
// EXPECT_WORDS: 671040000003
// EXPECT_WORDS: 673040000003
// EXPECT_WORDS: 673040000003
// EXPECT_WORDS: 675040000003
// EXPECT_WORDS: 675040000003
// EXPECT_WORDS: 677040000003
// EXPECT_WORDS: 677040000003
// EXPECT_AC: AC1 000000000000
unsigned in[192] = {0777000123, 0777000123, 0777000123, 0777000123, 0777000123, 0777000123, 0777000123, 0777000123, 0777000123, 0777000123, 0777000123, 0777000123, 0777000123, 0777000123, 0777000123, 0777000123, 0777000123, 0100000020, 0777000123, 05, 0777000123, 0100000020, 0777000123, 05, 0777000123, 0100000020, 0777000123, 05, 0777000123, 0100000020, 0777000123, 05, 0777000123, 0100000020, 0777000123, 05, 0777000123, 0100000020, 0777000123, 05, 0777000123, 0100000020, 0777000123, 05, 0777000123, 0100000020, 0777000123, 05, 0777000123, 0777000123, 0777000123, 0777000123, 0777000123, 0777000123, 0777000123, 0777000123, 0777000123, 0777000123, 0777000123, 0777000123, 0777000123, 0777000123, 0777000123, 0777000123, 0777000123, 0100000020, 0777000123, 05, 0777000123, 0100000020, 0777000123, 05, 0777000123, 0100000020, 0777000123, 05, 0777000123, 0100000020, 0777000123, 05, 0777000123, 0100000020, 0777000123, 05, 0777000123, 0100000020, 0777000123, 05, 0777000123, 0100000020, 0777000123, 05, 0777000123, 0100000020, 0777000123, 05, 0777000123, 0777000123, 0777000123, 0777000123, 0777000123, 0777000123, 0777000123, 0777000123, 0777000123, 0777000123, 0777000123, 0777000123, 0777000123, 0777000123, 0777000123, 0777000123, 0777000123, 0100000020, 0777000123, 05, 0777000123, 0100000020, 0777000123, 05, 0777000123, 0100000020, 0777000123, 05, 0777000123, 0100000020, 0777000123, 05, 0777000123, 0100000020, 0777000123, 05, 0777000123, 0100000020, 0777000123, 05, 0777000123, 0100000020, 0777000123, 05, 0777000123, 0100000020, 0777000123, 05, 0777000123, 0777000123, 0777000123, 0777000123, 0777000123, 0777000123, 0777000123, 0777000123, 0777000123, 0777000123, 0777000123, 0777000123, 0777000123, 0777000123, 0777000123, 0777000123, 0777000123, 0100000020, 0777000123, 05, 0777000123, 0100000020, 0777000123, 05, 0777000123, 0100000020, 0777000123, 05, 0777000123, 0100000020, 0777000123, 05, 0777000123, 0100000020, 0777000123, 05, 0777000123, 0100000020, 0777000123, 05, 0777000123, 0100000020, 0777000123, 05, 0777000123, 0100000020, 0777000123, 05};
unsigned out[224];
unsigned want[224] = {0777777777777, 0777000123, 0777777777777, 0777000123, 0777777777777, 0777000123, 0, 0777000123, 0, 0777000123, 0, 0777000123, 0, 0777000123, 0777777777777, 0777000123, 0777777777777, 0777000123, 0777777777777, 0777000123, 0777777777777, 0777000123, 0777777777777, 0777000123, 0, 0777000123, 0, 0777000123, 0, 0777000123, 0, 0777000123, 0777777777777, 0777000123, 0777777777777, 0777777777777, 0777000123, 0777777777777, 0, 0777000123, 0, 0, 0777000123, 0, 0777777777777, 0777000123, 0777777777777, 0777777777777, 0777000123, 0777777777777, 0, 0777000123, 0, 0, 0777000123, 0, 0777777777777, 0777000103, 0777777777777, 0777000123, 0777777777777, 0777000103, 0, 0777000123, 0, 0777000103, 0, 0777000123, 0, 0777000103, 0777777777777, 0777000123, 0777777777777, 0677000123, 0777777777777, 0577000123, 0777777777777, 0677000123, 0777777777777, 0577000123, 0, 0677000123, 0, 0577000123, 0, 0677000123, 0, 0577000123, 0777777777777, 0677000103, 0777777777777, 0777777777777, 0677000103, 0777777777777, 0, 0677000103, 0, 0, 0677000103, 0, 0777777777777, 0757000023, 0777777777777, 0777777777777, 0757000023, 0777777777777, 0, 0757000023, 0, 0, 0757000023, 0, 0777777777777, 0777000103, 0777777777777, 0777000323, 0777777777777, 0777000103, 0, 0777000323, 0, 0777000103, 0, 0777000323, 0, 0777000103, 0777777777777, 0777000323, 0777777777777, 0677000123, 0777777777777, 0577000123, 0777777777777, 0677000123, 0777777777777, 0577000123, 0, 0677000123, 0, 0577000123, 0, 0677000123, 0, 0577000123, 0777777777777, 0677000103, 0777777777777, 0777777777777, 0677000103, 0777777777777, 0, 0677000103, 0, 0, 0677000103, 0, 0777777777777, 0757000023, 0777777777777, 0777777777777, 0757000023, 0777777777777, 0, 0757000023, 0, 0, 0757000023, 0, 0777777777777, 0777000123, 0777777777777, 0777000323, 0777777777777, 0777000123, 0, 0777000323, 0, 0777000123, 0, 0777000323, 0, 0777000123, 0777777777777, 0777000323, 0777777777777, 0777000123, 0777777777777, 0777000123, 0777777777777, 0777000123, 0777777777777, 0777000123, 0, 0777000123, 0, 0777000123, 0, 0777000123, 0, 0777000123, 0777777777777, 0777000123, 0777777777777, 0777777777777, 0777000123, 0777777777777, 0, 0777000123, 0, 0, 0777000123, 0, 0777777777777, 0777000123, 0777777777777, 0777777777777, 0777000123, 0777777777777, 0, 0777000123, 0, 0, 0777000123, 0};
int main() {
    int i;
#if defined(__PDP10__)
    asm {
        move 01,g_in+0
        setzm g_out+0
        trn 01,020
        setom g_out+0
        movem 01,g_out+1
        move 01,g_in+1
        setzm g_out+2
        trn 01,0200
        setom g_out+2
        movem 01,g_out+3
        move 01,g_in+2
        setzm g_out+4
        trne 01,020
        setom g_out+4
        movem 01,g_out+5
        move 01,g_in+3
        setzm g_out+6
        trne 01,0200
        setom g_out+6
        movem 01,g_out+7
        move 01,g_in+4
        setzm g_out+8
        trna 01,020
        setom g_out+8
        movem 01,g_out+9
        move 01,g_in+5
        setzm g_out+10
        trna 01,0200
        setom g_out+10
        movem 01,g_out+11
        move 01,g_in+6
        setzm g_out+12
        trnn 01,020
        setom g_out+12
        movem 01,g_out+13
        move 01,g_in+7
        setzm g_out+14
        trnn 01,0200
        setom g_out+14
        movem 01,g_out+15
        move 01,g_in+8
        setzm g_out+16
        tln 01,0100
        setom g_out+16
        movem 01,g_out+17
        move 01,g_in+9
        setzm g_out+18
        tln 01,0200
        setom g_out+18
        movem 01,g_out+19
        move 01,g_in+10
        setzm g_out+20
        tlne 01,0100
        setom g_out+20
        movem 01,g_out+21
        move 01,g_in+11
        setzm g_out+22
        tlne 01,0200
        setom g_out+22
        movem 01,g_out+23
        move 01,g_in+12
        setzm g_out+24
        tlna 01,0100
        setom g_out+24
        movem 01,g_out+25
        move 01,g_in+13
        setzm g_out+26
        tlna 01,0200
        setom g_out+26
        movem 01,g_out+27
        move 01,g_in+14
        setzm g_out+28
        tlnn 01,0100
        setom g_out+28
        movem 01,g_out+29
        move 01,g_in+15
        setzm g_out+30
        tlnn 01,0200
        setom g_out+30
        movem 01,g_out+31
        move 01,g_in+16
        move 03,g_in+17
        setzm g_out+32
        tdn 01,03
        setom g_out+32
        movem 01,g_out+33
        move 01,g_in+18
        move 03,g_in+19
        setzm g_out+34
        tdn 01,03
        setom g_out+34
        move 01,g_in+20
        move 03,g_in+21
        setzm g_out+35
        tdne 01,03
        setom g_out+35
        movem 01,g_out+36
        move 01,g_in+22
        move 03,g_in+23
        setzm g_out+37
        tdne 01,03
        setom g_out+37
        move 01,g_in+24
        move 03,g_in+25
        setzm g_out+38
        tdna 01,03
        setom g_out+38
        movem 01,g_out+39
        move 01,g_in+26
        move 03,g_in+27
        setzm g_out+40
        tdna 01,03
        setom g_out+40
        move 01,g_in+28
        move 03,g_in+29
        setzm g_out+41
        tdnn 01,03
        setom g_out+41
        movem 01,g_out+42
        move 01,g_in+30
        move 03,g_in+31
        setzm g_out+43
        tdnn 01,03
        setom g_out+43
        move 01,g_in+32
        move 03,g_in+33
        setzm g_out+44
        tsn 01,03
        setom g_out+44
        movem 01,g_out+45
        move 01,g_in+34
        move 03,g_in+35
        setzm g_out+46
        tsn 01,03
        setom g_out+46
        move 01,g_in+36
        move 03,g_in+37
        setzm g_out+47
        tsne 01,03
        setom g_out+47
        movem 01,g_out+48
        move 01,g_in+38
        move 03,g_in+39
        setzm g_out+49
        tsne 01,03
        setom g_out+49
        move 01,g_in+40
        move 03,g_in+41
        setzm g_out+50
        tsna 01,03
        setom g_out+50
        movem 01,g_out+51
        move 01,g_in+42
        move 03,g_in+43
        setzm g_out+52
        tsna 01,03
        setom g_out+52
        move 01,g_in+44
        move 03,g_in+45
        setzm g_out+53
        tsnn 01,03
        setom g_out+53
        movem 01,g_out+54
        move 01,g_in+46
        move 03,g_in+47
        setzm g_out+55
        tsnn 01,03
        setom g_out+55
        move 01,g_in+48
        setzm g_out+56
        trz 01,020
        setom g_out+56
        movem 01,g_out+57
        move 01,g_in+49
        setzm g_out+58
        trz 01,0200
        setom g_out+58
        movem 01,g_out+59
        move 01,g_in+50
        setzm g_out+60
        trze 01,020
        setom g_out+60
        movem 01,g_out+61
        move 01,g_in+51
        setzm g_out+62
        trze 01,0200
        setom g_out+62
        movem 01,g_out+63
        move 01,g_in+52
        setzm g_out+64
        trza 01,020
        setom g_out+64
        movem 01,g_out+65
        move 01,g_in+53
        setzm g_out+66
        trza 01,0200
        setom g_out+66
        movem 01,g_out+67
        move 01,g_in+54
        setzm g_out+68
        trzn 01,020
        setom g_out+68
        movem 01,g_out+69
        move 01,g_in+55
        setzm g_out+70
        trzn 01,0200
        setom g_out+70
        movem 01,g_out+71
        move 01,g_in+56
        setzm g_out+72
        tlz 01,0100
        setom g_out+72
        movem 01,g_out+73
        move 01,g_in+57
        setzm g_out+74
        tlz 01,0200
        setom g_out+74
        movem 01,g_out+75
        move 01,g_in+58
        setzm g_out+76
        tlze 01,0100
        setom g_out+76
        movem 01,g_out+77
        move 01,g_in+59
        setzm g_out+78
        tlze 01,0200
        setom g_out+78
        movem 01,g_out+79
        move 01,g_in+60
        setzm g_out+80
        tlza 01,0100
        setom g_out+80
        movem 01,g_out+81
        move 01,g_in+61
        setzm g_out+82
        tlza 01,0200
        setom g_out+82
        movem 01,g_out+83
        move 01,g_in+62
        setzm g_out+84
        tlzn 01,0100
        setom g_out+84
        movem 01,g_out+85
        move 01,g_in+63
        setzm g_out+86
        tlzn 01,0200
        setom g_out+86
        movem 01,g_out+87
        move 01,g_in+64
        move 03,g_in+65
        setzm g_out+88
        tdz 01,03
        setom g_out+88
        movem 01,g_out+89
        move 01,g_in+66
        move 03,g_in+67
        setzm g_out+90
        tdz 01,03
        setom g_out+90
        move 01,g_in+68
        move 03,g_in+69
        setzm g_out+91
        tdze 01,03
        setom g_out+91
        movem 01,g_out+92
        move 01,g_in+70
        move 03,g_in+71
        setzm g_out+93
        tdze 01,03
        setom g_out+93
        move 01,g_in+72
        move 03,g_in+73
        setzm g_out+94
        tdza 01,03
        setom g_out+94
        movem 01,g_out+95
        move 01,g_in+74
        move 03,g_in+75
        setzm g_out+96
        tdza 01,03
        setom g_out+96
        move 01,g_in+76
        move 03,g_in+77
        setzm g_out+97
        tdzn 01,03
        setom g_out+97
        movem 01,g_out+98
        move 01,g_in+78
        move 03,g_in+79
        setzm g_out+99
        tdzn 01,03
        setom g_out+99
        move 01,g_in+80
        move 03,g_in+81
        setzm g_out+100
        tsz 01,03
        setom g_out+100
        movem 01,g_out+101
        move 01,g_in+82
        move 03,g_in+83
        setzm g_out+102
        tsz 01,03
        setom g_out+102
        move 01,g_in+84
        move 03,g_in+85
        setzm g_out+103
        tsze 01,03
        setom g_out+103
        movem 01,g_out+104
        move 01,g_in+86
        move 03,g_in+87
        setzm g_out+105
        tsze 01,03
        setom g_out+105
        move 01,g_in+88
        move 03,g_in+89
        setzm g_out+106
        tsza 01,03
        setom g_out+106
        movem 01,g_out+107
        move 01,g_in+90
        move 03,g_in+91
        setzm g_out+108
        tsza 01,03
        setom g_out+108
        move 01,g_in+92
        move 03,g_in+93
        setzm g_out+109
        tszn 01,03
        setom g_out+109
        movem 01,g_out+110
        move 01,g_in+94
        move 03,g_in+95
        setzm g_out+111
        tszn 01,03
        setom g_out+111
        move 01,g_in+96
        setzm g_out+112
        trc 01,020
        setom g_out+112
        movem 01,g_out+113
        move 01,g_in+97
        setzm g_out+114
        trc 01,0200
        setom g_out+114
        movem 01,g_out+115
        move 01,g_in+98
        setzm g_out+116
        trce 01,020
        setom g_out+116
        movem 01,g_out+117
        move 01,g_in+99
        setzm g_out+118
        trce 01,0200
        setom g_out+118
        movem 01,g_out+119
        move 01,g_in+100
        setzm g_out+120
        trca 01,020
        setom g_out+120
        movem 01,g_out+121
        move 01,g_in+101
        setzm g_out+122
        trca 01,0200
        setom g_out+122
        movem 01,g_out+123
        move 01,g_in+102
        setzm g_out+124
        trcn 01,020
        setom g_out+124
        movem 01,g_out+125
        move 01,g_in+103
        setzm g_out+126
        trcn 01,0200
        setom g_out+126
        movem 01,g_out+127
        move 01,g_in+104
        setzm g_out+128
        tlc 01,0100
        setom g_out+128
        movem 01,g_out+129
        move 01,g_in+105
        setzm g_out+130
        tlc 01,0200
        setom g_out+130
        movem 01,g_out+131
        move 01,g_in+106
        setzm g_out+132
        tlce 01,0100
        setom g_out+132
        movem 01,g_out+133
        move 01,g_in+107
        setzm g_out+134
        tlce 01,0200
        setom g_out+134
        movem 01,g_out+135
        move 01,g_in+108
        setzm g_out+136
        tlca 01,0100
        setom g_out+136
        movem 01,g_out+137
        move 01,g_in+109
        setzm g_out+138
        tlca 01,0200
        setom g_out+138
        movem 01,g_out+139
        move 01,g_in+110
        setzm g_out+140
        tlcn 01,0100
        setom g_out+140
        movem 01,g_out+141
        move 01,g_in+111
        setzm g_out+142
        tlcn 01,0200
        setom g_out+142
        movem 01,g_out+143
        move 01,g_in+112
        move 03,g_in+113
        setzm g_out+144
        tdc 01,03
        setom g_out+144
        movem 01,g_out+145
        move 01,g_in+114
        move 03,g_in+115
        setzm g_out+146
        tdc 01,03
        setom g_out+146
        move 01,g_in+116
        move 03,g_in+117
        setzm g_out+147
        tdce 01,03
        setom g_out+147
        movem 01,g_out+148
        move 01,g_in+118
        move 03,g_in+119
        setzm g_out+149
        tdce 01,03
        setom g_out+149
        move 01,g_in+120
        move 03,g_in+121
        setzm g_out+150
        tdca 01,03
        setom g_out+150
        movem 01,g_out+151
        move 01,g_in+122
        move 03,g_in+123
        setzm g_out+152
        tdca 01,03
        setom g_out+152
        move 01,g_in+124
        move 03,g_in+125
        setzm g_out+153
        tdcn 01,03
        setom g_out+153
        movem 01,g_out+154
        move 01,g_in+126
        move 03,g_in+127
        setzm g_out+155
        tdcn 01,03
        setom g_out+155
        move 01,g_in+128
        move 03,g_in+129
        setzm g_out+156
        tsc 01,03
        setom g_out+156
        movem 01,g_out+157
        move 01,g_in+130
        move 03,g_in+131
        setzm g_out+158
        tsc 01,03
        setom g_out+158
        move 01,g_in+132
        move 03,g_in+133
        setzm g_out+159
        tsce 01,03
        setom g_out+159
        movem 01,g_out+160
        move 01,g_in+134
        move 03,g_in+135
        setzm g_out+161
        tsce 01,03
        setom g_out+161
        move 01,g_in+136
        move 03,g_in+137
        setzm g_out+162
        tsca 01,03
        setom g_out+162
        movem 01,g_out+163
        move 01,g_in+138
        move 03,g_in+139
        setzm g_out+164
        tsca 01,03
        setom g_out+164
        move 01,g_in+140
        move 03,g_in+141
        setzm g_out+165
        tscn 01,03
        setom g_out+165
        movem 01,g_out+166
        move 01,g_in+142
        move 03,g_in+143
        setzm g_out+167
        tscn 01,03
        setom g_out+167
        move 01,g_in+144
        setzm g_out+168
        tro 01,020
        setom g_out+168
        movem 01,g_out+169
        move 01,g_in+145
        setzm g_out+170
        tro 01,0200
        setom g_out+170
        movem 01,g_out+171
        move 01,g_in+146
        setzm g_out+172
        troe 01,020
        setom g_out+172
        movem 01,g_out+173
        move 01,g_in+147
        setzm g_out+174
        troe 01,0200
        setom g_out+174
        movem 01,g_out+175
        move 01,g_in+148
        setzm g_out+176
        troa 01,020
        setom g_out+176
        movem 01,g_out+177
        move 01,g_in+149
        setzm g_out+178
        troa 01,0200
        setom g_out+178
        movem 01,g_out+179
        move 01,g_in+150
        setzm g_out+180
        tron 01,020
        setom g_out+180
        movem 01,g_out+181
        move 01,g_in+151
        setzm g_out+182
        tron 01,0200
        setom g_out+182
        movem 01,g_out+183
        move 01,g_in+152
        setzm g_out+184
        tlo 01,0100
        setom g_out+184
        movem 01,g_out+185
        move 01,g_in+153
        setzm g_out+186
        tlo 01,0200
        setom g_out+186
        movem 01,g_out+187
        move 01,g_in+154
        setzm g_out+188
        tloe 01,0100
        setom g_out+188
        movem 01,g_out+189
        move 01,g_in+155
        setzm g_out+190
        tloe 01,0200
        setom g_out+190
        movem 01,g_out+191
        move 01,g_in+156
        setzm g_out+192
        tloa 01,0100
        setom g_out+192
        movem 01,g_out+193
        move 01,g_in+157
        setzm g_out+194
        tloa 01,0200
        setom g_out+194
        movem 01,g_out+195
        move 01,g_in+158
        setzm g_out+196
        tlon 01,0100
        setom g_out+196
        movem 01,g_out+197
        move 01,g_in+159
        setzm g_out+198
        tlon 01,0200
        setom g_out+198
        movem 01,g_out+199
        move 01,g_in+160
        move 03,g_in+161
        setzm g_out+200
        tdo 01,03
        setom g_out+200
        movem 01,g_out+201
        move 01,g_in+162
        move 03,g_in+163
        setzm g_out+202
        tdo 01,03
        setom g_out+202
        move 01,g_in+164
        move 03,g_in+165
        setzm g_out+203
        tdoe 01,03
        setom g_out+203
        movem 01,g_out+204
        move 01,g_in+166
        move 03,g_in+167
        setzm g_out+205
        tdoe 01,03
        setom g_out+205
        move 01,g_in+168
        move 03,g_in+169
        setzm g_out+206
        tdoa 01,03
        setom g_out+206
        movem 01,g_out+207
        move 01,g_in+170
        move 03,g_in+171
        setzm g_out+208
        tdoa 01,03
        setom g_out+208
        move 01,g_in+172
        move 03,g_in+173
        setzm g_out+209
        tdon 01,03
        setom g_out+209
        movem 01,g_out+210
        move 01,g_in+174
        move 03,g_in+175
        setzm g_out+211
        tdon 01,03
        setom g_out+211
        move 01,g_in+176
        move 03,g_in+177
        setzm g_out+212
        tso 01,03
        setom g_out+212
        movem 01,g_out+213
        move 01,g_in+178
        move 03,g_in+179
        setzm g_out+214
        tso 01,03
        setom g_out+214
        move 01,g_in+180
        move 03,g_in+181
        setzm g_out+215
        tsoe 01,03
        setom g_out+215
        movem 01,g_out+216
        move 01,g_in+182
        move 03,g_in+183
        setzm g_out+217
        tsoe 01,03
        setom g_out+217
        move 01,g_in+184
        move 03,g_in+185
        setzm g_out+218
        tsoa 01,03
        setom g_out+218
        movem 01,g_out+219
        move 01,g_in+186
        move 03,g_in+187
        setzm g_out+220
        tsoa 01,03
        setom g_out+220
        move 01,g_in+188
        move 03,g_in+189
        setzm g_out+221
        tson 01,03
        setom g_out+221
        movem 01,g_out+222
        move 01,g_in+190
        move 03,g_in+191
        setzm g_out+223
        tson 01,03
        setom g_out+223
    }
#endif
    for (i = 0; i < 224; i++) {
        if (out[i] != want[i]) return i + 1;
    }
    return 0;
}
