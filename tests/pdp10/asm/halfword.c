// PDP-10 half word instructions: HxyF for every source/destination half, fill (none,
// zeros, ones, sign extension) and mode (basic, immediate, memory, self), plus XHLLI.
// EXPECT_WORDS: 500040000003
// EXPECT_WORDS: 501040432100
// EXPECT_WORDS: 502040000003
// EXPECT_WORDS: 503040000003
// EXPECT_WORDS: 510040000003
// EXPECT_WORDS: 511040432100
// EXPECT_WORDS: 512040000003
// EXPECT_WORDS: 513040000003
// EXPECT_WORDS: 520040000003
// EXPECT_WORDS: 521040432100
// EXPECT_WORDS: 522040000003
// EXPECT_WORDS: 523040000003
// EXPECT_WORDS: 530040000003
// EXPECT_WORDS: 531040432100
// EXPECT_WORDS: 532040000003
// EXPECT_WORDS: 533040000003
// EXPECT_WORDS: 504040000003
// EXPECT_WORDS: 505040432100
// EXPECT_WORDS: 506040000003
// EXPECT_WORDS: 507040000003
// EXPECT_WORDS: 514040000003
// EXPECT_WORDS: 515040432100
// EXPECT_WORDS: 516040000003
// EXPECT_WORDS: 517040000003
// EXPECT_WORDS: 524040000003
// EXPECT_WORDS: 525040432100
// EXPECT_WORDS: 526040000003
// EXPECT_WORDS: 527040000003
// EXPECT_WORDS: 534040000003
// EXPECT_WORDS: 535040432100
// EXPECT_WORDS: 536040000003
// EXPECT_WORDS: 537040000003
// EXPECT_WORDS: 544040000003
// EXPECT_WORDS: 545040432100
// EXPECT_WORDS: 546040000003
// EXPECT_WORDS: 547040000003
// EXPECT_WORDS: 554040000003
// EXPECT_WORDS: 555040432100
// EXPECT_WORDS: 556040000003
// EXPECT_WORDS: 557040000003
// EXPECT_WORDS: 564040000003
// EXPECT_WORDS: 565040432100
// EXPECT_WORDS: 566040000003
// EXPECT_WORDS: 567040000003
// EXPECT_WORDS: 574040000003
// EXPECT_WORDS: 575040432100
// EXPECT_WORDS: 576040000003
// EXPECT_WORDS: 577040000003
// EXPECT_WORDS: 540040000003
// EXPECT_WORDS: 541040432100
// EXPECT_WORDS: 542040000003
// EXPECT_WORDS: 543040000003
// EXPECT_WORDS: 550040000003
// EXPECT_WORDS: 551040432100
// EXPECT_WORDS: 552040000003
// EXPECT_WORDS: 553040000003
// EXPECT_WORDS: 560040000003
// EXPECT_WORDS: 561040432100
// EXPECT_WORDS: 562040000003
// EXPECT_WORDS: 563040000003
// EXPECT_WORDS: 570040000003
// EXPECT_WORDS: 571040432100
// EXPECT_WORDS: 572040000003
// EXPECT_WORDS: 573040000003
// EXPECT_WORDS: 501040432100
// EXPECT_AC: AC1 000000000000
unsigned in[113] = {0654321765432, 0412345012345, 0654321765432, 0412345012345, 0654321765432, 0, 0412345012345, 0654321765432, 0412345012345, 0654321765432, 0412345012345, 0654321765432, 0, 0412345012345, 0654321765432, 0412345012345, 0654321765432, 0412345012345, 0654321765432, 0, 0412345012345, 0654321765432, 0412345012345, 0654321765432, 0412345012345, 0654321765432, 0, 0412345012345, 0654321765432, 0412345012345, 0654321765432, 0412345012345, 0654321765432, 0, 0412345012345, 0654321765432, 0412345012345, 0654321765432, 0412345012345, 0654321765432, 0, 0412345012345, 0654321765432, 0412345012345, 0654321765432, 0412345012345, 0654321765432, 0, 0412345012345, 0654321765432, 0412345012345, 0654321765432, 0412345012345, 0654321765432, 0, 0412345012345, 0654321765432, 0412345012345, 0654321765432, 0412345012345, 0654321765432, 0, 0412345012345, 0654321765432, 0412345012345, 0654321765432, 0412345012345, 0654321765432, 0, 0412345012345, 0654321765432, 0412345012345, 0654321765432, 0412345012345, 0654321765432, 0, 0412345012345, 0654321765432, 0412345012345, 0654321765432, 0412345012345, 0654321765432, 0, 0412345012345, 0654321765432, 0412345012345, 0654321765432, 0412345012345, 0654321765432, 0, 0412345012345, 0654321765432, 0412345012345, 0654321765432, 0412345012345, 0654321765432, 0, 0412345012345, 0654321765432, 0412345012345, 0654321765432, 0412345012345, 0654321765432, 0, 0412345012345, 0654321765432, 0412345012345, 0654321765432, 0412345012345, 0654321765432, 0, 0412345012345, 0654321765432};
unsigned out[81];
unsigned want[81] = {0412345765432, 0765432, 0412345765432, 0412345012345, 0412345012345, 0412345000000, 0, 0412345000000, 0412345000000, 0412345000000, 0412345777777, 0777777, 0412345777777, 0412345777777, 0412345777777, 0412345777777, 0, 0412345777777, 0412345777777, 0412345777777, 012345765432, 0432100765432, 012345765432, 012345012345, 012345012345, 012345000000, 0432100000000, 012345000000, 012345000000, 012345000000, 012345777777, 0432100777777, 012345777777, 012345777777, 012345777777, 012345000000, 0432100777777, 012345000000, 012345000000, 012345000000, 0654321412345, 0654321000000, 0654321412345, 0412345412345, 0412345412345, 0412345, 0, 0412345, 0412345, 0412345, 0777777412345, 0777777000000, 0777777412345, 0777777412345, 0777777412345, 0777777412345, 0, 0777777412345, 0777777412345, 0777777412345, 0654321012345, 0654321432100, 0654321012345, 0412345012345, 0412345012345, 012345, 0432100, 012345, 012345, 012345, 0777777012345, 0777777432100, 0777777012345, 0777777012345, 0777777012345, 012345, 0777777432100, 012345, 012345, 012345, 0765432};
int main() {
    int i;
#if defined(__PDP10__)
    asm {
        move 01,g_in+0
        move 03,g_in+1
        hll 01,03
        movem 01,g_out+0
        move 01,g_in+2
        hlli 01,0432100
        movem 01,g_out+1
        move 01,g_in+3
        move 03,g_in+4
        hllm 01,03
        movem 03,g_out+2
        move 01,g_in+5
        move 03,g_in+6
        hlls 01,03
        movem 01,g_out+3
        movem 03,g_out+4
        move 01,g_in+7
        move 03,g_in+8
        hllz 01,03
        movem 01,g_out+5
        move 01,g_in+9
        hllzi 01,0432100
        movem 01,g_out+6
        move 01,g_in+10
        move 03,g_in+11
        hllzm 01,03
        movem 03,g_out+7
        move 01,g_in+12
        move 03,g_in+13
        hllzs 01,03
        movem 01,g_out+8
        movem 03,g_out+9
        move 01,g_in+14
        move 03,g_in+15
        hllo 01,03
        movem 01,g_out+10
        move 01,g_in+16
        hlloi 01,0432100
        movem 01,g_out+11
        move 01,g_in+17
        move 03,g_in+18
        hllom 01,03
        movem 03,g_out+12
        move 01,g_in+19
        move 03,g_in+20
        hllos 01,03
        movem 01,g_out+13
        movem 03,g_out+14
        move 01,g_in+21
        move 03,g_in+22
        hlle 01,03
        movem 01,g_out+15
        move 01,g_in+23
        hllei 01,0432100
        movem 01,g_out+16
        move 01,g_in+24
        move 03,g_in+25
        hllem 01,03
        movem 03,g_out+17
        move 01,g_in+26
        move 03,g_in+27
        hlles 01,03
        movem 01,g_out+18
        movem 03,g_out+19
        move 01,g_in+28
        move 03,g_in+29
        hrl 01,03
        movem 01,g_out+20
        move 01,g_in+30
        hrli 01,0432100
        movem 01,g_out+21
        move 01,g_in+31
        move 03,g_in+32
        hrlm 01,03
        movem 03,g_out+22
        move 01,g_in+33
        move 03,g_in+34
        hrls 01,03
        movem 01,g_out+23
        movem 03,g_out+24
        move 01,g_in+35
        move 03,g_in+36
        hrlz 01,03
        movem 01,g_out+25
        move 01,g_in+37
        hrlzi 01,0432100
        movem 01,g_out+26
        move 01,g_in+38
        move 03,g_in+39
        hrlzm 01,03
        movem 03,g_out+27
        move 01,g_in+40
        move 03,g_in+41
        hrlzs 01,03
        movem 01,g_out+28
        movem 03,g_out+29
        move 01,g_in+42
        move 03,g_in+43
        hrlo 01,03
        movem 01,g_out+30
        move 01,g_in+44
        hrloi 01,0432100
        movem 01,g_out+31
        move 01,g_in+45
        move 03,g_in+46
        hrlom 01,03
        movem 03,g_out+32
        move 01,g_in+47
        move 03,g_in+48
        hrlos 01,03
        movem 01,g_out+33
        movem 03,g_out+34
        move 01,g_in+49
        move 03,g_in+50
        hrle 01,03
        movem 01,g_out+35
        move 01,g_in+51
        hrlei 01,0432100
        movem 01,g_out+36
        move 01,g_in+52
        move 03,g_in+53
        hrlem 01,03
        movem 03,g_out+37
        move 01,g_in+54
        move 03,g_in+55
        hrles 01,03
        movem 01,g_out+38
        movem 03,g_out+39
        move 01,g_in+56
        move 03,g_in+57
        hlr 01,03
        movem 01,g_out+40
        move 01,g_in+58
        hlri 01,0432100
        movem 01,g_out+41
        move 01,g_in+59
        move 03,g_in+60
        hlrm 01,03
        movem 03,g_out+42
        move 01,g_in+61
        move 03,g_in+62
        hlrs 01,03
        movem 01,g_out+43
        movem 03,g_out+44
        move 01,g_in+63
        move 03,g_in+64
        hlrz 01,03
        movem 01,g_out+45
        move 01,g_in+65
        hlrzi 01,0432100
        movem 01,g_out+46
        move 01,g_in+66
        move 03,g_in+67
        hlrzm 01,03
        movem 03,g_out+47
        move 01,g_in+68
        move 03,g_in+69
        hlrzs 01,03
        movem 01,g_out+48
        movem 03,g_out+49
        move 01,g_in+70
        move 03,g_in+71
        hlro 01,03
        movem 01,g_out+50
        move 01,g_in+72
        hlroi 01,0432100
        movem 01,g_out+51
        move 01,g_in+73
        move 03,g_in+74
        hlrom 01,03
        movem 03,g_out+52
        move 01,g_in+75
        move 03,g_in+76
        hlros 01,03
        movem 01,g_out+53
        movem 03,g_out+54
        move 01,g_in+77
        move 03,g_in+78
        hlre 01,03
        movem 01,g_out+55
        move 01,g_in+79
        hlrei 01,0432100
        movem 01,g_out+56
        move 01,g_in+80
        move 03,g_in+81
        hlrem 01,03
        movem 03,g_out+57
        move 01,g_in+82
        move 03,g_in+83
        hlres 01,03
        movem 01,g_out+58
        movem 03,g_out+59
        move 01,g_in+84
        move 03,g_in+85
        hrr 01,03
        movem 01,g_out+60
        move 01,g_in+86
        hrri 01,0432100
        movem 01,g_out+61
        move 01,g_in+87
        move 03,g_in+88
        hrrm 01,03
        movem 03,g_out+62
        move 01,g_in+89
        move 03,g_in+90
        hrrs 01,03
        movem 01,g_out+63
        movem 03,g_out+64
        move 01,g_in+91
        move 03,g_in+92
        hrrz 01,03
        movem 01,g_out+65
        move 01,g_in+93
        hrrzi 01,0432100
        movem 01,g_out+66
        move 01,g_in+94
        move 03,g_in+95
        hrrzm 01,03
        movem 03,g_out+67
        move 01,g_in+96
        move 03,g_in+97
        hrrzs 01,03
        movem 01,g_out+68
        movem 03,g_out+69
        move 01,g_in+98
        move 03,g_in+99
        hrro 01,03
        movem 01,g_out+70
        move 01,g_in+100
        hrroi 01,0432100
        movem 01,g_out+71
        move 01,g_in+101
        move 03,g_in+102
        hrrom 01,03
        movem 03,g_out+72
        move 01,g_in+103
        move 03,g_in+104
        hrros 01,03
        movem 01,g_out+73
        movem 03,g_out+74
        move 01,g_in+105
        move 03,g_in+106
        hrre 01,03
        movem 01,g_out+75
        move 01,g_in+107
        hrrei 01,0432100
        movem 01,g_out+76
        move 01,g_in+108
        move 03,g_in+109
        hrrem 01,03
        movem 03,g_out+77
        move 01,g_in+110
        move 03,g_in+111
        hrres 01,03
        movem 01,g_out+78
        movem 03,g_out+79
        move 01,g_in+112
        xhlli 01,0432100
        movem 01,g_out+80
    }
#endif
    for (i = 0; i < 81; i++) {
        if (out[i] != want[i]) return i + 1;
    }
    return 0;
}
