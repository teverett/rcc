// PDP-10 Boolean instructions (all sixteen functions, each in its basic, immediate,
// memory and both modes), plus the OR aliases and XMOVEI (SETMI in section 0).
// EXPECT_WORDS: 400040000003
// EXPECT_WORDS: 401040654321
// EXPECT_WORDS: 402040000003
// EXPECT_WORDS: 403040000003
// EXPECT_WORDS: 404040000003
// EXPECT_WORDS: 405040654321
// EXPECT_WORDS: 406040000003
// EXPECT_WORDS: 407040000003
// EXPECT_WORDS: 410040000003
// EXPECT_WORDS: 411040654321
// EXPECT_WORDS: 412040000003
// EXPECT_WORDS: 413040000003
// EXPECT_WORDS: 414040000003
// EXPECT_WORDS: 415040654321
// EXPECT_WORDS: 416040000003
// EXPECT_WORDS: 417040000003
// EXPECT_WORDS: 420040000003
// EXPECT_WORDS: 421040654321
// EXPECT_WORDS: 422040000003
// EXPECT_WORDS: 423040000003
// EXPECT_WORDS: 424040000003
// EXPECT_WORDS: 425040654321
// EXPECT_WORDS: 426040000003
// EXPECT_WORDS: 427040000003
// EXPECT_WORDS: 430040000003
// EXPECT_WORDS: 431040654321
// EXPECT_WORDS: 432040000003
// EXPECT_WORDS: 433040000003
// EXPECT_WORDS: 434040000003
// EXPECT_WORDS: 435040654321
// EXPECT_WORDS: 436040000003
// EXPECT_WORDS: 437040000003
// EXPECT_WORDS: 440040000003
// EXPECT_WORDS: 441040654321
// EXPECT_WORDS: 442040000003
// EXPECT_WORDS: 443040000003
// EXPECT_WORDS: 444040000003
// EXPECT_WORDS: 445040654321
// EXPECT_WORDS: 446040000003
// EXPECT_WORDS: 447040000003
// EXPECT_WORDS: 450040000003
// EXPECT_WORDS: 451040654321
// EXPECT_WORDS: 452040000003
// EXPECT_WORDS: 453040000003
// EXPECT_WORDS: 454040000003
// EXPECT_WORDS: 455040654321
// EXPECT_WORDS: 456040000003
// EXPECT_WORDS: 457040000003
// EXPECT_WORDS: 460040000003
// EXPECT_WORDS: 461040654321
// EXPECT_WORDS: 462040000003
// EXPECT_WORDS: 463040000003
// EXPECT_WORDS: 464040000003
// EXPECT_WORDS: 465040654321
// EXPECT_WORDS: 466040000003
// EXPECT_WORDS: 467040000003
// EXPECT_WORDS: 470040000003
// EXPECT_WORDS: 471040654321
// EXPECT_WORDS: 472040000003
// EXPECT_WORDS: 473040000003
// EXPECT_WORDS: 474040000003
// EXPECT_WORDS: 475040654321
// EXPECT_WORDS: 476040000003
// EXPECT_WORDS: 477040000003
// EXPECT_WORDS: 434040000003
// EXPECT_WORDS: 435040654321
// EXPECT_WORDS: 436040000003
// EXPECT_WORDS: 437040000003
// EXPECT_WORDS: 415040654321
// EXPECT_AC: AC1 000000000000
unsigned in[120] = {0707070707070, 0123456123456, 0707070707070, 0707070707070, 0123456123456, 0707070707070, 0123456123456, 0707070707070, 0123456123456, 0707070707070, 0707070707070, 0123456123456, 0707070707070, 0123456123456, 0707070707070, 0123456123456, 0707070707070, 0707070707070, 0123456123456, 0707070707070, 0123456123456, 0707070707070, 0123456123456, 0707070707070, 0707070707070, 0123456123456, 0707070707070, 0123456123456, 0707070707070, 0123456123456, 0707070707070, 0707070707070, 0123456123456, 0707070707070, 0123456123456, 0707070707070, 0123456123456, 0707070707070, 0707070707070, 0123456123456, 0707070707070, 0123456123456, 0707070707070, 0123456123456, 0707070707070, 0707070707070, 0123456123456, 0707070707070, 0123456123456, 0707070707070, 0123456123456, 0707070707070, 0707070707070, 0123456123456, 0707070707070, 0123456123456, 0707070707070, 0123456123456, 0707070707070, 0707070707070, 0123456123456, 0707070707070, 0123456123456, 0707070707070, 0123456123456, 0707070707070, 0707070707070, 0123456123456, 0707070707070, 0123456123456, 0707070707070, 0123456123456, 0707070707070, 0707070707070, 0123456123456, 0707070707070, 0123456123456, 0707070707070, 0123456123456, 0707070707070, 0707070707070, 0123456123456, 0707070707070, 0123456123456, 0707070707070, 0123456123456, 0707070707070, 0707070707070, 0123456123456, 0707070707070, 0123456123456, 0707070707070, 0123456123456, 0707070707070, 0707070707070, 0123456123456, 0707070707070, 0123456123456, 0707070707070, 0123456123456, 0707070707070, 0707070707070, 0123456123456, 0707070707070, 0123456123456, 0707070707070, 0123456123456, 0707070707070, 0707070707070, 0123456123456, 0707070707070, 0123456123456, 0707070707070, 0123456123456, 0707070707070, 0707070707070, 0123456123456, 0707070707070, 0123456123456, 0707070707070};
unsigned out[120];
unsigned want[120] = {0, 0123456123456, 0, 0707070707070, 0, 0, 0, 0103050103050, 0123456123456, 0604020, 0707070707070, 0103050103050, 0103050103050, 0103050103050, 020406020406, 0123456123456, 050301, 0707070707070, 020406020406, 020406020406, 020406020406, 0123456123456, 0123456123456, 0654321, 0707070707070, 0123456123456, 0123456123456, 0123456123456, 0604020604020, 0123456123456, 0707070103050, 0707070707070, 0604020604020, 0604020604020, 0604020604020, 0707070707070, 0123456123456, 0707070707070, 0707070707070, 0707070707070, 0707070707070, 0707070707070, 0624426624426, 0123456123456, 0707070153351, 0707070707070, 0624426624426, 0624426624426, 0624426624426, 0727476727476, 0123456123456, 0707070757371, 0707070707070, 0727476727476, 0727476727476, 0727476727476, 050301050301, 0123456123456, 070707020406, 0707070707070, 050301050301, 050301050301, 050301050301, 0153351153351, 0123456123456, 070707624426, 0707070707070, 0153351153351, 0153351153351, 0153351153351, 070707070707, 0123456123456, 070707070707, 0707070707070, 070707070707, 070707070707, 070707070707, 0173757173757, 0123456123456, 070707674727, 0707070707070, 0173757173757, 0173757173757, 0173757173757, 0654321654321, 0123456123456, 0777777123456, 0707070707070, 0654321654321, 0654321654321, 0654321654321, 0757371757371, 0123456123456, 0777777727476, 0707070707070, 0757371757371, 0757371757371, 0757371757371, 0674727674727, 0123456123456, 0777777173757, 0707070707070, 0674727674727, 0674727674727, 0674727674727, 0777777777777, 0123456123456, 0777777777777, 0707070707070, 0777777777777, 0777777777777, 0777777777777, 0727476727476, 0123456123456, 0707070757371, 0707070707070, 0727476727476, 0727476727476, 0727476727476, 0654321};
int main() {
    int i;
#if defined(__PDP10__)
    asm {
        move 01,g_in+0
        move 03,g_in+1
        setz 01,03
        movem 01,g_out+0
        movem 03,g_out+1
        move 01,g_in+2
        setzi 01,0654321
        movem 01,g_out+2
        move 01,g_in+3
        move 03,g_in+4
        setzm 01,03
        movem 01,g_out+3
        movem 03,g_out+4
        move 01,g_in+5
        move 03,g_in+6
        setzb 01,03
        movem 01,g_out+5
        movem 03,g_out+6
        move 01,g_in+7
        move 03,g_in+8
        and 01,03
        movem 01,g_out+7
        movem 03,g_out+8
        move 01,g_in+9
        andi 01,0654321
        movem 01,g_out+9
        move 01,g_in+10
        move 03,g_in+11
        andm 01,03
        movem 01,g_out+10
        movem 03,g_out+11
        move 01,g_in+12
        move 03,g_in+13
        andb 01,03
        movem 01,g_out+12
        movem 03,g_out+13
        move 01,g_in+14
        move 03,g_in+15
        andca 01,03
        movem 01,g_out+14
        movem 03,g_out+15
        move 01,g_in+16
        andcai 01,0654321
        movem 01,g_out+16
        move 01,g_in+17
        move 03,g_in+18
        andcam 01,03
        movem 01,g_out+17
        movem 03,g_out+18
        move 01,g_in+19
        move 03,g_in+20
        andcab 01,03
        movem 01,g_out+19
        movem 03,g_out+20
        move 01,g_in+21
        move 03,g_in+22
        setm 01,03
        movem 01,g_out+21
        movem 03,g_out+22
        move 01,g_in+23
        setmi 01,0654321
        movem 01,g_out+23
        move 01,g_in+24
        move 03,g_in+25
        setmm 01,03
        movem 01,g_out+24
        movem 03,g_out+25
        move 01,g_in+26
        move 03,g_in+27
        setmb 01,03
        movem 01,g_out+26
        movem 03,g_out+27
        move 01,g_in+28
        move 03,g_in+29
        andcm 01,03
        movem 01,g_out+28
        movem 03,g_out+29
        move 01,g_in+30
        andcmi 01,0654321
        movem 01,g_out+30
        move 01,g_in+31
        move 03,g_in+32
        andcmm 01,03
        movem 01,g_out+31
        movem 03,g_out+32
        move 01,g_in+33
        move 03,g_in+34
        andcmb 01,03
        movem 01,g_out+33
        movem 03,g_out+34
        move 01,g_in+35
        move 03,g_in+36
        seta 01,03
        movem 01,g_out+35
        movem 03,g_out+36
        move 01,g_in+37
        setai 01,0654321
        movem 01,g_out+37
        move 01,g_in+38
        move 03,g_in+39
        setam 01,03
        movem 01,g_out+38
        movem 03,g_out+39
        move 01,g_in+40
        move 03,g_in+41
        setab 01,03
        movem 01,g_out+40
        movem 03,g_out+41
        move 01,g_in+42
        move 03,g_in+43
        xor 01,03
        movem 01,g_out+42
        movem 03,g_out+43
        move 01,g_in+44
        xori 01,0654321
        movem 01,g_out+44
        move 01,g_in+45
        move 03,g_in+46
        xorm 01,03
        movem 01,g_out+45
        movem 03,g_out+46
        move 01,g_in+47
        move 03,g_in+48
        xorb 01,03
        movem 01,g_out+47
        movem 03,g_out+48
        move 01,g_in+49
        move 03,g_in+50
        ior 01,03
        movem 01,g_out+49
        movem 03,g_out+50
        move 01,g_in+51
        iori 01,0654321
        movem 01,g_out+51
        move 01,g_in+52
        move 03,g_in+53
        iorm 01,03
        movem 01,g_out+52
        movem 03,g_out+53
        move 01,g_in+54
        move 03,g_in+55
        iorb 01,03
        movem 01,g_out+54
        movem 03,g_out+55
        move 01,g_in+56
        move 03,g_in+57
        andcb 01,03
        movem 01,g_out+56
        movem 03,g_out+57
        move 01,g_in+58
        andcbi 01,0654321
        movem 01,g_out+58
        move 01,g_in+59
        move 03,g_in+60
        andcbm 01,03
        movem 01,g_out+59
        movem 03,g_out+60
        move 01,g_in+61
        move 03,g_in+62
        andcbb 01,03
        movem 01,g_out+61
        movem 03,g_out+62
        move 01,g_in+63
        move 03,g_in+64
        eqv 01,03
        movem 01,g_out+63
        movem 03,g_out+64
        move 01,g_in+65
        eqvi 01,0654321
        movem 01,g_out+65
        move 01,g_in+66
        move 03,g_in+67
        eqvm 01,03
        movem 01,g_out+66
        movem 03,g_out+67
        move 01,g_in+68
        move 03,g_in+69
        eqvb 01,03
        movem 01,g_out+68
        movem 03,g_out+69
        move 01,g_in+70
        move 03,g_in+71
        setca 01,03
        movem 01,g_out+70
        movem 03,g_out+71
        move 01,g_in+72
        setcai 01,0654321
        movem 01,g_out+72
        move 01,g_in+73
        move 03,g_in+74
        setcam 01,03
        movem 01,g_out+73
        movem 03,g_out+74
        move 01,g_in+75
        move 03,g_in+76
        setcab 01,03
        movem 01,g_out+75
        movem 03,g_out+76
        move 01,g_in+77
        move 03,g_in+78
        orca 01,03
        movem 01,g_out+77
        movem 03,g_out+78
        move 01,g_in+79
        orcai 01,0654321
        movem 01,g_out+79
        move 01,g_in+80
        move 03,g_in+81
        orcam 01,03
        movem 01,g_out+80
        movem 03,g_out+81
        move 01,g_in+82
        move 03,g_in+83
        orcab 01,03
        movem 01,g_out+82
        movem 03,g_out+83
        move 01,g_in+84
        move 03,g_in+85
        setcm 01,03
        movem 01,g_out+84
        movem 03,g_out+85
        move 01,g_in+86
        setcmi 01,0654321
        movem 01,g_out+86
        move 01,g_in+87
        move 03,g_in+88
        setcmm 01,03
        movem 01,g_out+87
        movem 03,g_out+88
        move 01,g_in+89
        move 03,g_in+90
        setcmb 01,03
        movem 01,g_out+89
        movem 03,g_out+90
        move 01,g_in+91
        move 03,g_in+92
        orcm 01,03
        movem 01,g_out+91
        movem 03,g_out+92
        move 01,g_in+93
        orcmi 01,0654321
        movem 01,g_out+93
        move 01,g_in+94
        move 03,g_in+95
        orcmm 01,03
        movem 01,g_out+94
        movem 03,g_out+95
        move 01,g_in+96
        move 03,g_in+97
        orcmb 01,03
        movem 01,g_out+96
        movem 03,g_out+97
        move 01,g_in+98
        move 03,g_in+99
        orcb 01,03
        movem 01,g_out+98
        movem 03,g_out+99
        move 01,g_in+100
        orcbi 01,0654321
        movem 01,g_out+100
        move 01,g_in+101
        move 03,g_in+102
        orcbm 01,03
        movem 01,g_out+101
        movem 03,g_out+102
        move 01,g_in+103
        move 03,g_in+104
        orcbb 01,03
        movem 01,g_out+103
        movem 03,g_out+104
        move 01,g_in+105
        move 03,g_in+106
        seto 01,03
        movem 01,g_out+105
        movem 03,g_out+106
        move 01,g_in+107
        setoi 01,0654321
        movem 01,g_out+107
        move 01,g_in+108
        move 03,g_in+109
        setom 01,03
        movem 01,g_out+108
        movem 03,g_out+109
        move 01,g_in+110
        move 03,g_in+111
        setob 01,03
        movem 01,g_out+110
        movem 03,g_out+111
        move 01,g_in+112
        move 03,g_in+113
        or 01,03
        movem 01,g_out+112
        movem 03,g_out+113
        move 01,g_in+114
        ori 01,0654321
        movem 01,g_out+114
        move 01,g_in+115
        move 03,g_in+116
        orm 01,03
        movem 01,g_out+115
        movem 03,g_out+116
        move 01,g_in+117
        move 03,g_in+118
        orb 01,03
        movem 01,g_out+117
        movem 03,g_out+118
        move 01,g_in+119
        xmovei 01,0654321
        movem 01,g_out+119
    }
#endif
    for (i = 0; i < 120; i++) {
        if (out[i] != want[i]) return i + 1;
    }
    return 0;
}
