// PDP-10 arithmetic testing: CAI, CAM, JUMP, SKIP, AOJ, AOS, SOJ, SOS with every
// condition (never, L, E, LE, A, GE, N, G), on values below, equal to and above the
// comparand.
// EXPECT_WORDS: 300040000005
// EXPECT_WORDS: 310040000003
// EXPECT_WORDS: 300040000005
// EXPECT_WORDS: 310040000003
// EXPECT_WORDS: 300040000005
// EXPECT_WORDS: 310040000003
// EXPECT_WORDS: 310040000003
// EXPECT_WORDS: 330040000003
// EXPECT_WORDS: 330000000003
// EXPECT_WORDS: 330040000003
// EXPECT_WORDS: 330000000003
// EXPECT_WORDS: 330040000003
// EXPECT_WORDS: 330000000003
// EXPECT_WORDS: 350040000003
// EXPECT_WORDS: 370040000003
// EXPECT_WORDS: 350040000003
// EXPECT_WORDS: 370040000003
// EXPECT_WORDS: 350040000003
// EXPECT_WORDS: 370040000003
// EXPECT_WORDS: 350040000003
// EXPECT_WORDS: 370040000003
// EXPECT_WORDS: 350000000003
// EXPECT_WORDS: 301040000005
// EXPECT_WORDS: 311040000003
// EXPECT_WORDS: 301040000005
// EXPECT_WORDS: 311040000003
// EXPECT_WORDS: 301040000005
// EXPECT_WORDS: 311040000003
// EXPECT_WORDS: 311040000003
// EXPECT_WORDS: 331040000003
// EXPECT_WORDS: 331000000003
// EXPECT_WORDS: 331040000003
// EXPECT_WORDS: 331000000003
// EXPECT_WORDS: 331040000003
// EXPECT_WORDS: 331000000003
// EXPECT_WORDS: 351040000003
// EXPECT_WORDS: 371040000003
// EXPECT_WORDS: 351040000003
// EXPECT_WORDS: 371040000003
// EXPECT_WORDS: 351040000003
// EXPECT_WORDS: 371040000003
// EXPECT_WORDS: 351040000003
// EXPECT_WORDS: 371040000003
// EXPECT_WORDS: 351000000003
// EXPECT_WORDS: 302040000005
// EXPECT_WORDS: 312040000003
// EXPECT_WORDS: 302040000005
// EXPECT_WORDS: 312040000003
// EXPECT_WORDS: 302040000005
// EXPECT_WORDS: 312040000003
// EXPECT_WORDS: 312040000003
// EXPECT_WORDS: 332040000003
// EXPECT_WORDS: 332000000003
// EXPECT_WORDS: 332040000003
// EXPECT_WORDS: 332000000003
// EXPECT_WORDS: 332040000003
// EXPECT_WORDS: 332000000003
// EXPECT_WORDS: 352040000003
// EXPECT_WORDS: 372040000003
// EXPECT_WORDS: 352040000003
// EXPECT_WORDS: 372040000003
// EXPECT_WORDS: 352040000003
// EXPECT_WORDS: 372040000003
// EXPECT_WORDS: 352040000003
// EXPECT_WORDS: 372040000003
// EXPECT_WORDS: 352000000003
// EXPECT_WORDS: 303040000005
// EXPECT_WORDS: 313040000003
// EXPECT_WORDS: 303040000005
// EXPECT_WORDS: 313040000003
// EXPECT_WORDS: 303040000005
// EXPECT_WORDS: 313040000003
// EXPECT_WORDS: 313040000003
// EXPECT_WORDS: 333040000003
// EXPECT_WORDS: 333000000003
// EXPECT_WORDS: 333040000003
// EXPECT_WORDS: 333000000003
// EXPECT_WORDS: 333040000003
// EXPECT_WORDS: 333000000003
// EXPECT_WORDS: 353040000003
// EXPECT_WORDS: 373040000003
// EXPECT_WORDS: 353040000003
// EXPECT_WORDS: 373040000003
// EXPECT_WORDS: 353040000003
// EXPECT_WORDS: 373040000003
// EXPECT_WORDS: 353040000003
// EXPECT_WORDS: 373040000003
// EXPECT_WORDS: 353000000003
// EXPECT_WORDS: 304040000005
// EXPECT_WORDS: 314040000003
// EXPECT_WORDS: 304040000005
// EXPECT_WORDS: 314040000003
// EXPECT_WORDS: 304040000005
// EXPECT_WORDS: 314040000003
// EXPECT_WORDS: 314040000003
// EXPECT_WORDS: 334040000003
// EXPECT_WORDS: 334000000003
// EXPECT_WORDS: 334040000003
// EXPECT_WORDS: 334000000003
// EXPECT_WORDS: 334040000003
// EXPECT_WORDS: 334000000003
// EXPECT_WORDS: 354040000003
// EXPECT_WORDS: 374040000003
// EXPECT_WORDS: 354040000003
// EXPECT_WORDS: 374040000003
// EXPECT_WORDS: 354040000003
// EXPECT_WORDS: 374040000003
// EXPECT_WORDS: 354040000003
// EXPECT_WORDS: 374040000003
// EXPECT_WORDS: 354000000003
// EXPECT_WORDS: 305040000005
// EXPECT_WORDS: 315040000003
// EXPECT_WORDS: 305040000005
// EXPECT_WORDS: 315040000003
// EXPECT_WORDS: 305040000005
// EXPECT_WORDS: 315040000003
// EXPECT_WORDS: 315040000003
// EXPECT_WORDS: 335040000003
// EXPECT_WORDS: 335000000003
// EXPECT_WORDS: 335040000003
// EXPECT_WORDS: 335000000003
// EXPECT_WORDS: 335040000003
// EXPECT_WORDS: 335000000003
// EXPECT_WORDS: 355040000003
// EXPECT_WORDS: 375040000003
// EXPECT_WORDS: 355040000003
// EXPECT_WORDS: 375040000003
// EXPECT_WORDS: 355040000003
// EXPECT_WORDS: 375040000003
// EXPECT_WORDS: 355040000003
// EXPECT_WORDS: 375040000003
// EXPECT_WORDS: 355000000003
// EXPECT_WORDS: 306040000005
// EXPECT_WORDS: 316040000003
// EXPECT_WORDS: 306040000005
// EXPECT_WORDS: 316040000003
// EXPECT_WORDS: 306040000005
// EXPECT_WORDS: 316040000003
// EXPECT_WORDS: 316040000003
// EXPECT_WORDS: 336040000003
// EXPECT_WORDS: 336000000003
// EXPECT_WORDS: 336040000003
// EXPECT_WORDS: 336000000003
// EXPECT_WORDS: 336040000003
// EXPECT_WORDS: 336000000003
// EXPECT_WORDS: 356040000003
// EXPECT_WORDS: 376040000003
// EXPECT_WORDS: 356040000003
// EXPECT_WORDS: 376040000003
// EXPECT_WORDS: 356040000003
// EXPECT_WORDS: 376040000003
// EXPECT_WORDS: 356040000003
// EXPECT_WORDS: 376040000003
// EXPECT_WORDS: 356000000003
// EXPECT_WORDS: 307040000005
// EXPECT_WORDS: 317040000003
// EXPECT_WORDS: 307040000005
// EXPECT_WORDS: 317040000003
// EXPECT_WORDS: 307040000005
// EXPECT_WORDS: 317040000003
// EXPECT_WORDS: 317040000003
// EXPECT_WORDS: 337040000003
// EXPECT_WORDS: 337000000003
// EXPECT_WORDS: 337040000003
// EXPECT_WORDS: 337000000003
// EXPECT_WORDS: 337040000003
// EXPECT_WORDS: 337000000003
// EXPECT_WORDS: 357040000003
// EXPECT_WORDS: 377040000003
// EXPECT_WORDS: 357040000003
// EXPECT_WORDS: 377040000003
// EXPECT_WORDS: 357040000003
// EXPECT_WORDS: 377040000003
// EXPECT_WORDS: 357040000003
// EXPECT_WORDS: 377040000003
// EXPECT_WORDS: 357000000003
// EXPECT_AC: AC1 000000000000
unsigned in[416] = {04, 04, 05, 05, 05, 05, 06, 06, 05, 0777777777777, 01, 0777777777775, 0143, 0777777777775, 0143, 0777777777775, 0, 0143, 0, 0143, 0, 03, 0143, 03, 0143, 03, 0777777777776, 0143, 0777777777776, 0777777777776, 0143, 0777777777776, 0777777777777, 0143, 0777777777777, 0777777777777, 0143, 0777777777777, 0, 0143, 0, 0, 0143, 0, 01, 0143, 01, 01, 0143, 01, 0143, 07, 04, 04, 05, 05, 05, 05, 06, 06, 05, 0777777777777, 01, 0777777777775, 0143, 0777777777775, 0143, 0777777777775, 0, 0143, 0, 0143, 0, 03, 0143, 03, 0143, 03, 0777777777776, 0143, 0777777777776, 0777777777776, 0143, 0777777777776, 0777777777777, 0143, 0777777777777, 0777777777777, 0143, 0777777777777, 0, 0143, 0, 0, 0143, 0, 01, 0143, 01, 01, 0143, 01, 0143, 07, 04, 04, 05, 05, 05, 05, 06, 06, 05, 0777777777777, 01, 0777777777775, 0143, 0777777777775, 0143, 0777777777775, 0, 0143, 0, 0143, 0, 03, 0143, 03, 0143, 03, 0777777777776, 0143, 0777777777776, 0777777777776, 0143, 0777777777776, 0777777777777, 0143, 0777777777777, 0777777777777, 0143, 0777777777777, 0, 0143, 0, 0, 0143, 0, 01, 0143, 01, 01, 0143, 01, 0143, 07, 04, 04, 05, 05, 05, 05, 06, 06, 05, 0777777777777, 01, 0777777777775, 0143, 0777777777775, 0143, 0777777777775, 0, 0143, 0, 0143, 0, 03, 0143, 03, 0143, 03, 0777777777776, 0143, 0777777777776, 0777777777776, 0143, 0777777777776, 0777777777777, 0143, 0777777777777, 0777777777777, 0143, 0777777777777, 0, 0143, 0, 0, 0143, 0, 01, 0143, 01, 01, 0143, 01, 0143, 07, 04, 04, 05, 05, 05, 05, 06, 06, 05, 0777777777777, 01, 0777777777775, 0143, 0777777777775, 0143, 0777777777775, 0, 0143, 0, 0143, 0, 03, 0143, 03, 0143, 03, 0777777777776, 0143, 0777777777776, 0777777777776, 0143, 0777777777776, 0777777777777, 0143, 0777777777777, 0777777777777, 0143, 0777777777777, 0, 0143, 0, 0, 0143, 0, 01, 0143, 01, 01, 0143, 01, 0143, 07, 04, 04, 05, 05, 05, 05, 06, 06, 05, 0777777777777, 01, 0777777777775, 0143, 0777777777775, 0143, 0777777777775, 0, 0143, 0, 0143, 0, 03, 0143, 03, 0143, 03, 0777777777776, 0143, 0777777777776, 0777777777776, 0143, 0777777777776, 0777777777777, 0143, 0777777777777, 0777777777777, 0143, 0777777777777, 0, 0143, 0, 0, 0143, 0, 01, 0143, 01, 01, 0143, 01, 0143, 07, 04, 04, 05, 05, 05, 05, 06, 06, 05, 0777777777777, 01, 0777777777775, 0143, 0777777777775, 0143, 0777777777775, 0, 0143, 0, 0143, 0, 03, 0143, 03, 0143, 03, 0777777777776, 0143, 0777777777776, 0777777777776, 0143, 0777777777776, 0777777777777, 0143, 0777777777777, 0777777777777, 0143, 0777777777777, 0, 0143, 0, 0, 0143, 0, 01, 0143, 01, 01, 0143, 01, 0143, 07, 04, 04, 05, 05, 05, 05, 06, 06, 05, 0777777777777, 01, 0777777777775, 0143, 0777777777775, 0143, 0777777777775, 0, 0143, 0, 0143, 0, 03, 0143, 03, 0143, 03, 0777777777776, 0143, 0777777777776, 0777777777776, 0143, 0777777777776, 0777777777777, 0143, 0777777777777, 0777777777777, 0143, 0777777777777, 0, 0143, 0, 0, 0143, 0, 01, 0143, 01, 01, 0143, 01, 0143, 07};
unsigned out[520];
unsigned want[520] = {0777777777777, 0777777777777, 0777777777777, 0777777777777, 0777777777777, 0777777777777, 0777777777777, 0777777777777, 0777777777777, 0777777777775, 0777777777777, 0143, 0777777777777, 0777777777777, 0, 0777777777777, 0143, 0777777777777, 0777777777777, 03, 0777777777777, 0143, 0777777777777, 0777777777777, 0777777777777, 0777777777777, 0777777777777, 0777777777777, 0777777777775, 0777777777777, 0777777777775, 0777777777775, 0777777777777, 0, 0777777777777, 0, 0, 0777777777777, 0777777777776, 0777777777777, 0777777777776, 0777777777776, 0777777777777, 01, 0777777777777, 01, 01, 0777777777777, 0777777777777, 0777777777777, 0777777777777, 0777777777777, 0777777777777, 02, 0777777777777, 02, 02, 0777777777777, 0, 0777777777777, 0, 0, 0777777777777, 0143, 010, 0, 0, 0777777777777, 0777777777777, 0777777777777, 0777777777777, 0, 0, 0, 0777777777775, 0, 0143, 0777777777777, 0777777777777, 0, 0777777777777, 0143, 0777777777777, 0777777777777, 03, 0777777777777, 0143, 0, 0777777777777, 0, 0777777777777, 0777777777777, 0, 0777777777775, 0, 0777777777775, 0777777777775, 0777777777777, 0, 0777777777777, 0, 0, 0, 0777777777776, 0, 0777777777776, 0777777777776, 0777777777777, 01, 0777777777777, 01, 01, 0, 0777777777777, 0, 0777777777777, 0777777777777, 0777777777777, 02, 0777777777777, 02, 02, 0777777777777, 0, 0777777777777, 0, 0, 0777777777777, 0143, 010, 0777777777777, 0777777777777, 0, 0, 0777777777777, 0777777777777, 0777777777777, 0777777777777, 0777777777777, 0777777777775, 0777777777777, 0143, 0, 0, 0, 0, 0143, 0777777777777, 0777777777777, 03, 0777777777777, 0143, 0777777777777, 0777777777777, 0777777777777, 0777777777777, 0777777777777, 0777777777777, 0777777777775, 0777777777777, 0777777777775, 0777777777775, 0, 0, 0, 0, 0, 0777777777777, 0777777777776, 0777777777777, 0777777777776, 0777777777776, 0777777777777, 01, 0777777777777, 01, 01, 0777777777777, 0777777777777, 0777777777777, 0777777777777, 0777777777777, 0777777777777, 02, 0777777777777, 02, 02, 0, 0, 0, 0, 0, 0777777777777, 0143, 010, 0, 0, 0, 0, 0777777777777, 0777777777777, 0, 0, 0, 0777777777775, 0, 0143, 0, 0, 0, 0, 0143, 0777777777777, 0777777777777, 03, 0777777777777, 0143, 0, 0777777777777, 0, 0777777777777, 0777777777777, 0, 0777777777775, 0, 0777777777775, 0777777777775, 0, 0, 0, 0, 0, 0, 0777777777776, 0, 0777777777776, 0777777777776, 0777777777777, 01, 0777777777777, 01, 01, 0, 0777777777777, 0, 0777777777777, 0777777777777, 0777777777777, 02, 0777777777777, 02, 02, 0, 0, 0, 0, 0, 0777777777777, 0143, 010, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0777777777775, 0, 0143, 0, 0, 0, 0, 0143, 0, 0, 03, 0, 0143, 0, 0777777777777, 0, 0777777777777, 0777777777777, 0, 0777777777775, 0, 0777777777775, 0777777777775, 0, 0, 0, 0, 0, 0, 0777777777776, 0, 0777777777776, 0777777777776, 0, 01, 0, 01, 01, 0, 0777777777777, 0, 0777777777777, 0777777777777, 0, 02, 0, 02, 02, 0, 0, 0, 0, 0, 0, 0143, 010, 0777777777777, 0777777777777, 0, 0, 0, 0, 0777777777777, 0777777777777, 0777777777777, 0777777777775, 0777777777777, 0143, 0, 0, 0, 0, 0143, 0, 0, 03, 0, 0143, 0777777777777, 0777777777777, 0777777777777, 0777777777777, 0777777777777, 0777777777777, 0777777777775, 0777777777777, 0777777777775, 0777777777775, 0, 0, 0, 0, 0, 0777777777777, 0777777777776, 0777777777777, 0777777777776, 0777777777776, 0, 01, 0, 01, 01, 0777777777777, 0777777777777, 0777777777777, 0777777777777, 0777777777777, 0, 02, 0, 02, 02, 0, 0, 0, 0, 0, 0, 0143, 010, 0, 0, 0777777777777, 0777777777777, 0, 0, 0, 0, 0, 0777777777775, 0, 0143, 0777777777777, 0777777777777, 0, 0777777777777, 0143, 0, 0, 03, 0, 0143, 0, 0777777777777, 0, 0777777777777, 0777777777777, 0, 0777777777775, 0, 0777777777775, 0777777777775, 0777777777777, 0, 0777777777777, 0, 0, 0, 0777777777776, 0, 0777777777776, 0777777777776, 0, 01, 0, 01, 01, 0, 0777777777777, 0, 0777777777777, 0777777777777, 0, 02, 0, 02, 02, 0777777777777, 0, 0777777777777, 0, 0, 0, 0143, 010, 0777777777777, 0777777777777, 0777777777777, 0777777777777, 0, 0, 0777777777777, 0777777777777, 0777777777777, 0777777777775, 0777777777777, 0143, 0777777777777, 0777777777777, 0, 0777777777777, 0143, 0, 0, 03, 0, 0143, 0777777777777, 0777777777777, 0777777777777, 0777777777777, 0777777777777, 0777777777777, 0777777777775, 0777777777777, 0777777777775, 0777777777775, 0777777777777, 0, 0777777777777, 0, 0, 0777777777777, 0777777777776, 0777777777777, 0777777777776, 0777777777776, 0, 01, 0, 01, 01, 0777777777777, 0777777777777, 0777777777777, 0777777777777, 0777777777777, 0, 02, 0, 02, 02, 0777777777777, 0, 0777777777777, 0, 0, 0, 0143, 010};
int main() {
    int i;
#if defined(__PDP10__)
    asm {
        move 01,g_in+0
        setzm g_out+0
        cai 01,05
        setom g_out+0
        move 01,g_in+1
        move 03,g_in+2
        setzm g_out+1
        cam 01,03
        setom g_out+1
        move 01,g_in+3
        setzm g_out+2
        cai 01,05
        setom g_out+2
        move 01,g_in+4
        move 03,g_in+5
        setzm g_out+3
        cam 01,03
        setom g_out+3
        move 01,g_in+6
        setzm g_out+4
        cai 01,05
        setom g_out+4
        move 01,g_in+7
        move 03,g_in+8
        setzm g_out+5
        cam 01,03
        setom g_out+5
        move 01,g_in+9
        move 03,g_in+10
        setzm g_out+6
        cam 01,03
        setom g_out+6
        move 01,g_in+11
        setzm g_out+7
        jump 01,compar1
        setom g_out+7
compar1:
        move 01,g_in+12
        move 03,g_in+13
        setzm g_out+8
        skip 01,03
        setom g_out+8
        movem 01,g_out+9
        move 0,g_in+14
        move 03,g_in+15
        setzm g_out+10
        skip 0,03
        setom g_out+10
        movem 0,g_out+11
        move 01,g_in+16
        setzm g_out+12
        jump 01,compar2
        setom g_out+12
compar2:
        move 01,g_in+17
        move 03,g_in+18
        setzm g_out+13
        skip 01,03
        setom g_out+13
        movem 01,g_out+14
        move 0,g_in+19
        move 03,g_in+20
        setzm g_out+15
        skip 0,03
        setom g_out+15
        movem 0,g_out+16
        move 01,g_in+21
        setzm g_out+17
        jump 01,compar3
        setom g_out+17
compar3:
        move 01,g_in+22
        move 03,g_in+23
        setzm g_out+18
        skip 01,03
        setom g_out+18
        movem 01,g_out+19
        move 0,g_in+24
        move 03,g_in+25
        setzm g_out+20
        skip 0,03
        setom g_out+20
        movem 0,g_out+21
        move 01,g_in+26
        setzm g_out+22
        aoj 01,compar4
        setom g_out+22
compar4:
        movem 01,g_out+23
        move 01,g_in+27
        move 03,g_in+28
        setzm g_out+24
        aos 01,03
        setom g_out+24
        movem 01,g_out+25
        movem 03,g_out+26
        move 01,g_in+29
        setzm g_out+27
        soj 01,compar5
        setom g_out+27
compar5:
        movem 01,g_out+28
        move 01,g_in+30
        move 03,g_in+31
        setzm g_out+29
        sos 01,03
        setom g_out+29
        movem 01,g_out+30
        movem 03,g_out+31
        move 01,g_in+32
        setzm g_out+32
        aoj 01,compar6
        setom g_out+32
compar6:
        movem 01,g_out+33
        move 01,g_in+33
        move 03,g_in+34
        setzm g_out+34
        aos 01,03
        setom g_out+34
        movem 01,g_out+35
        movem 03,g_out+36
        move 01,g_in+35
        setzm g_out+37
        soj 01,compar7
        setom g_out+37
compar7:
        movem 01,g_out+38
        move 01,g_in+36
        move 03,g_in+37
        setzm g_out+39
        sos 01,03
        setom g_out+39
        movem 01,g_out+40
        movem 03,g_out+41
        move 01,g_in+38
        setzm g_out+42
        aoj 01,compar8
        setom g_out+42
compar8:
        movem 01,g_out+43
        move 01,g_in+39
        move 03,g_in+40
        setzm g_out+44
        aos 01,03
        setom g_out+44
        movem 01,g_out+45
        movem 03,g_out+46
        move 01,g_in+41
        setzm g_out+47
        soj 01,compar9
        setom g_out+47
compar9:
        movem 01,g_out+48
        move 01,g_in+42
        move 03,g_in+43
        setzm g_out+49
        sos 01,03
        setom g_out+49
        movem 01,g_out+50
        movem 03,g_out+51
        move 01,g_in+44
        setzm g_out+52
        aoj 01,compar10
        setom g_out+52
compar10:
        movem 01,g_out+53
        move 01,g_in+45
        move 03,g_in+46
        setzm g_out+54
        aos 01,03
        setom g_out+54
        movem 01,g_out+55
        movem 03,g_out+56
        move 01,g_in+47
        setzm g_out+57
        soj 01,compar11
        setom g_out+57
compar11:
        movem 01,g_out+58
        move 01,g_in+48
        move 03,g_in+49
        setzm g_out+59
        sos 01,03
        setom g_out+59
        movem 01,g_out+60
        movem 03,g_out+61
        move 0,g_in+50
        move 03,g_in+51
        setzm g_out+62
        aos 0,03
        setom g_out+62
        movem 0,g_out+63
        movem 03,g_out+64
        move 01,g_in+52
        setzm g_out+65
        cail 01,05
        setom g_out+65
        move 01,g_in+53
        move 03,g_in+54
        setzm g_out+66
        caml 01,03
        setom g_out+66
        move 01,g_in+55
        setzm g_out+67
        cail 01,05
        setom g_out+67
        move 01,g_in+56
        move 03,g_in+57
        setzm g_out+68
        caml 01,03
        setom g_out+68
        move 01,g_in+58
        setzm g_out+69
        cail 01,05
        setom g_out+69
        move 01,g_in+59
        move 03,g_in+60
        setzm g_out+70
        caml 01,03
        setom g_out+70
        move 01,g_in+61
        move 03,g_in+62
        setzm g_out+71
        caml 01,03
        setom g_out+71
        move 01,g_in+63
        setzm g_out+72
        jumpl 01,compar12
        setom g_out+72
compar12:
        move 01,g_in+64
        move 03,g_in+65
        setzm g_out+73
        skipl 01,03
        setom g_out+73
        movem 01,g_out+74
        move 0,g_in+66
        move 03,g_in+67
        setzm g_out+75
        skipl 0,03
        setom g_out+75
        movem 0,g_out+76
        move 01,g_in+68
        setzm g_out+77
        jumpl 01,compar13
        setom g_out+77
compar13:
        move 01,g_in+69
        move 03,g_in+70
        setzm g_out+78
        skipl 01,03
        setom g_out+78
        movem 01,g_out+79
        move 0,g_in+71
        move 03,g_in+72
        setzm g_out+80
        skipl 0,03
        setom g_out+80
        movem 0,g_out+81
        move 01,g_in+73
        setzm g_out+82
        jumpl 01,compar14
        setom g_out+82
compar14:
        move 01,g_in+74
        move 03,g_in+75
        setzm g_out+83
        skipl 01,03
        setom g_out+83
        movem 01,g_out+84
        move 0,g_in+76
        move 03,g_in+77
        setzm g_out+85
        skipl 0,03
        setom g_out+85
        movem 0,g_out+86
        move 01,g_in+78
        setzm g_out+87
        aojl 01,compar15
        setom g_out+87
compar15:
        movem 01,g_out+88
        move 01,g_in+79
        move 03,g_in+80
        setzm g_out+89
        aosl 01,03
        setom g_out+89
        movem 01,g_out+90
        movem 03,g_out+91
        move 01,g_in+81
        setzm g_out+92
        sojl 01,compar16
        setom g_out+92
compar16:
        movem 01,g_out+93
        move 01,g_in+82
        move 03,g_in+83
        setzm g_out+94
        sosl 01,03
        setom g_out+94
        movem 01,g_out+95
        movem 03,g_out+96
        move 01,g_in+84
        setzm g_out+97
        aojl 01,compar17
        setom g_out+97
compar17:
        movem 01,g_out+98
        move 01,g_in+85
        move 03,g_in+86
        setzm g_out+99
        aosl 01,03
        setom g_out+99
        movem 01,g_out+100
        movem 03,g_out+101
        move 01,g_in+87
        setzm g_out+102
        sojl 01,compar18
        setom g_out+102
compar18:
        movem 01,g_out+103
        move 01,g_in+88
        move 03,g_in+89
        setzm g_out+104
        sosl 01,03
        setom g_out+104
        movem 01,g_out+105
        movem 03,g_out+106
        move 01,g_in+90
        setzm g_out+107
        aojl 01,compar19
        setom g_out+107
compar19:
        movem 01,g_out+108
        move 01,g_in+91
        move 03,g_in+92
        setzm g_out+109
        aosl 01,03
        setom g_out+109
        movem 01,g_out+110
        movem 03,g_out+111
        move 01,g_in+93
        setzm g_out+112
        sojl 01,compar20
        setom g_out+112
compar20:
        movem 01,g_out+113
        move 01,g_in+94
        move 03,g_in+95
        setzm g_out+114
        sosl 01,03
        setom g_out+114
        movem 01,g_out+115
        movem 03,g_out+116
        move 01,g_in+96
        setzm g_out+117
        aojl 01,compar21
        setom g_out+117
compar21:
        movem 01,g_out+118
        move 01,g_in+97
        move 03,g_in+98
        setzm g_out+119
        aosl 01,03
        setom g_out+119
        movem 01,g_out+120
        movem 03,g_out+121
        move 01,g_in+99
        setzm g_out+122
        sojl 01,compar22
        setom g_out+122
compar22:
        movem 01,g_out+123
        move 01,g_in+100
        move 03,g_in+101
        setzm g_out+124
        sosl 01,03
        setom g_out+124
        movem 01,g_out+125
        movem 03,g_out+126
        move 0,g_in+102
        move 03,g_in+103
        setzm g_out+127
        aosl 0,03
        setom g_out+127
        movem 0,g_out+128
        movem 03,g_out+129
        move 01,g_in+104
        setzm g_out+130
        caie 01,05
        setom g_out+130
        move 01,g_in+105
        move 03,g_in+106
        setzm g_out+131
        came 01,03
        setom g_out+131
        move 01,g_in+107
        setzm g_out+132
        caie 01,05
        setom g_out+132
        move 01,g_in+108
        move 03,g_in+109
        setzm g_out+133
        came 01,03
        setom g_out+133
        move 01,g_in+110
        setzm g_out+134
        caie 01,05
        setom g_out+134
        move 01,g_in+111
        move 03,g_in+112
        setzm g_out+135
        came 01,03
        setom g_out+135
        move 01,g_in+113
        move 03,g_in+114
        setzm g_out+136
        came 01,03
        setom g_out+136
        move 01,g_in+115
        setzm g_out+137
        jumpe 01,compar23
        setom g_out+137
compar23:
        move 01,g_in+116
        move 03,g_in+117
        setzm g_out+138
        skipe 01,03
        setom g_out+138
        movem 01,g_out+139
        move 0,g_in+118
        move 03,g_in+119
        setzm g_out+140
        skipe 0,03
        setom g_out+140
        movem 0,g_out+141
        move 01,g_in+120
        setzm g_out+142
        jumpe 01,compar24
        setom g_out+142
compar24:
        move 01,g_in+121
        move 03,g_in+122
        setzm g_out+143
        skipe 01,03
        setom g_out+143
        movem 01,g_out+144
        move 0,g_in+123
        move 03,g_in+124
        setzm g_out+145
        skipe 0,03
        setom g_out+145
        movem 0,g_out+146
        move 01,g_in+125
        setzm g_out+147
        jumpe 01,compar25
        setom g_out+147
compar25:
        move 01,g_in+126
        move 03,g_in+127
        setzm g_out+148
        skipe 01,03
        setom g_out+148
        movem 01,g_out+149
        move 0,g_in+128
        move 03,g_in+129
        setzm g_out+150
        skipe 0,03
        setom g_out+150
        movem 0,g_out+151
        move 01,g_in+130
        setzm g_out+152
        aoje 01,compar26
        setom g_out+152
compar26:
        movem 01,g_out+153
        move 01,g_in+131
        move 03,g_in+132
        setzm g_out+154
        aose 01,03
        setom g_out+154
        movem 01,g_out+155
        movem 03,g_out+156
        move 01,g_in+133
        setzm g_out+157
        soje 01,compar27
        setom g_out+157
compar27:
        movem 01,g_out+158
        move 01,g_in+134
        move 03,g_in+135
        setzm g_out+159
        sose 01,03
        setom g_out+159
        movem 01,g_out+160
        movem 03,g_out+161
        move 01,g_in+136
        setzm g_out+162
        aoje 01,compar28
        setom g_out+162
compar28:
        movem 01,g_out+163
        move 01,g_in+137
        move 03,g_in+138
        setzm g_out+164
        aose 01,03
        setom g_out+164
        movem 01,g_out+165
        movem 03,g_out+166
        move 01,g_in+139
        setzm g_out+167
        soje 01,compar29
        setom g_out+167
compar29:
        movem 01,g_out+168
        move 01,g_in+140
        move 03,g_in+141
        setzm g_out+169
        sose 01,03
        setom g_out+169
        movem 01,g_out+170
        movem 03,g_out+171
        move 01,g_in+142
        setzm g_out+172
        aoje 01,compar30
        setom g_out+172
compar30:
        movem 01,g_out+173
        move 01,g_in+143
        move 03,g_in+144
        setzm g_out+174
        aose 01,03
        setom g_out+174
        movem 01,g_out+175
        movem 03,g_out+176
        move 01,g_in+145
        setzm g_out+177
        soje 01,compar31
        setom g_out+177
compar31:
        movem 01,g_out+178
        move 01,g_in+146
        move 03,g_in+147
        setzm g_out+179
        sose 01,03
        setom g_out+179
        movem 01,g_out+180
        movem 03,g_out+181
        move 01,g_in+148
        setzm g_out+182
        aoje 01,compar32
        setom g_out+182
compar32:
        movem 01,g_out+183
        move 01,g_in+149
        move 03,g_in+150
        setzm g_out+184
        aose 01,03
        setom g_out+184
        movem 01,g_out+185
        movem 03,g_out+186
        move 01,g_in+151
        setzm g_out+187
        soje 01,compar33
        setom g_out+187
compar33:
        movem 01,g_out+188
        move 01,g_in+152
        move 03,g_in+153
        setzm g_out+189
        sose 01,03
        setom g_out+189
        movem 01,g_out+190
        movem 03,g_out+191
        move 0,g_in+154
        move 03,g_in+155
        setzm g_out+192
        aose 0,03
        setom g_out+192
        movem 0,g_out+193
        movem 03,g_out+194
        move 01,g_in+156
        setzm g_out+195
        caile 01,05
        setom g_out+195
        move 01,g_in+157
        move 03,g_in+158
        setzm g_out+196
        camle 01,03
        setom g_out+196
        move 01,g_in+159
        setzm g_out+197
        caile 01,05
        setom g_out+197
        move 01,g_in+160
        move 03,g_in+161
        setzm g_out+198
        camle 01,03
        setom g_out+198
        move 01,g_in+162
        setzm g_out+199
        caile 01,05
        setom g_out+199
        move 01,g_in+163
        move 03,g_in+164
        setzm g_out+200
        camle 01,03
        setom g_out+200
        move 01,g_in+165
        move 03,g_in+166
        setzm g_out+201
        camle 01,03
        setom g_out+201
        move 01,g_in+167
        setzm g_out+202
        jumple 01,compar34
        setom g_out+202
compar34:
        move 01,g_in+168
        move 03,g_in+169
        setzm g_out+203
        skiple 01,03
        setom g_out+203
        movem 01,g_out+204
        move 0,g_in+170
        move 03,g_in+171
        setzm g_out+205
        skiple 0,03
        setom g_out+205
        movem 0,g_out+206
        move 01,g_in+172
        setzm g_out+207
        jumple 01,compar35
        setom g_out+207
compar35:
        move 01,g_in+173
        move 03,g_in+174
        setzm g_out+208
        skiple 01,03
        setom g_out+208
        movem 01,g_out+209
        move 0,g_in+175
        move 03,g_in+176
        setzm g_out+210
        skiple 0,03
        setom g_out+210
        movem 0,g_out+211
        move 01,g_in+177
        setzm g_out+212
        jumple 01,compar36
        setom g_out+212
compar36:
        move 01,g_in+178
        move 03,g_in+179
        setzm g_out+213
        skiple 01,03
        setom g_out+213
        movem 01,g_out+214
        move 0,g_in+180
        move 03,g_in+181
        setzm g_out+215
        skiple 0,03
        setom g_out+215
        movem 0,g_out+216
        move 01,g_in+182
        setzm g_out+217
        aojle 01,compar37
        setom g_out+217
compar37:
        movem 01,g_out+218
        move 01,g_in+183
        move 03,g_in+184
        setzm g_out+219
        aosle 01,03
        setom g_out+219
        movem 01,g_out+220
        movem 03,g_out+221
        move 01,g_in+185
        setzm g_out+222
        sojle 01,compar38
        setom g_out+222
compar38:
        movem 01,g_out+223
        move 01,g_in+186
        move 03,g_in+187
        setzm g_out+224
        sosle 01,03
        setom g_out+224
        movem 01,g_out+225
        movem 03,g_out+226
        move 01,g_in+188
        setzm g_out+227
        aojle 01,compar39
        setom g_out+227
compar39:
        movem 01,g_out+228
        move 01,g_in+189
        move 03,g_in+190
        setzm g_out+229
        aosle 01,03
        setom g_out+229
        movem 01,g_out+230
        movem 03,g_out+231
        move 01,g_in+191
        setzm g_out+232
        sojle 01,compar40
        setom g_out+232
compar40:
        movem 01,g_out+233
        move 01,g_in+192
        move 03,g_in+193
        setzm g_out+234
        sosle 01,03
        setom g_out+234
        movem 01,g_out+235
        movem 03,g_out+236
        move 01,g_in+194
        setzm g_out+237
        aojle 01,compar41
        setom g_out+237
compar41:
        movem 01,g_out+238
        move 01,g_in+195
        move 03,g_in+196
        setzm g_out+239
        aosle 01,03
        setom g_out+239
        movem 01,g_out+240
        movem 03,g_out+241
        move 01,g_in+197
        setzm g_out+242
        sojle 01,compar42
        setom g_out+242
compar42:
        movem 01,g_out+243
        move 01,g_in+198
        move 03,g_in+199
        setzm g_out+244
        sosle 01,03
        setom g_out+244
        movem 01,g_out+245
        movem 03,g_out+246
        move 01,g_in+200
        setzm g_out+247
        aojle 01,compar43
        setom g_out+247
compar43:
        movem 01,g_out+248
        move 01,g_in+201
        move 03,g_in+202
        setzm g_out+249
        aosle 01,03
        setom g_out+249
        movem 01,g_out+250
        movem 03,g_out+251
        move 01,g_in+203
        setzm g_out+252
        sojle 01,compar44
        setom g_out+252
compar44:
        movem 01,g_out+253
        move 01,g_in+204
        move 03,g_in+205
        setzm g_out+254
        sosle 01,03
        setom g_out+254
        movem 01,g_out+255
        movem 03,g_out+256
        move 0,g_in+206
        move 03,g_in+207
        setzm g_out+257
        aosle 0,03
        setom g_out+257
        movem 0,g_out+258
        movem 03,g_out+259
        move 01,g_in+208
        setzm g_out+260
        caia 01,05
        setom g_out+260
        move 01,g_in+209
        move 03,g_in+210
        setzm g_out+261
        cama 01,03
        setom g_out+261
        move 01,g_in+211
        setzm g_out+262
        caia 01,05
        setom g_out+262
        move 01,g_in+212
        move 03,g_in+213
        setzm g_out+263
        cama 01,03
        setom g_out+263
        move 01,g_in+214
        setzm g_out+264
        caia 01,05
        setom g_out+264
        move 01,g_in+215
        move 03,g_in+216
        setzm g_out+265
        cama 01,03
        setom g_out+265
        move 01,g_in+217
        move 03,g_in+218
        setzm g_out+266
        cama 01,03
        setom g_out+266
        move 01,g_in+219
        setzm g_out+267
        jumpa 01,compar45
        setom g_out+267
compar45:
        move 01,g_in+220
        move 03,g_in+221
        setzm g_out+268
        skipa 01,03
        setom g_out+268
        movem 01,g_out+269
        move 0,g_in+222
        move 03,g_in+223
        setzm g_out+270
        skipa 0,03
        setom g_out+270
        movem 0,g_out+271
        move 01,g_in+224
        setzm g_out+272
        jumpa 01,compar46
        setom g_out+272
compar46:
        move 01,g_in+225
        move 03,g_in+226
        setzm g_out+273
        skipa 01,03
        setom g_out+273
        movem 01,g_out+274
        move 0,g_in+227
        move 03,g_in+228
        setzm g_out+275
        skipa 0,03
        setom g_out+275
        movem 0,g_out+276
        move 01,g_in+229
        setzm g_out+277
        jumpa 01,compar47
        setom g_out+277
compar47:
        move 01,g_in+230
        move 03,g_in+231
        setzm g_out+278
        skipa 01,03
        setom g_out+278
        movem 01,g_out+279
        move 0,g_in+232
        move 03,g_in+233
        setzm g_out+280
        skipa 0,03
        setom g_out+280
        movem 0,g_out+281
        move 01,g_in+234
        setzm g_out+282
        aoja 01,compar48
        setom g_out+282
compar48:
        movem 01,g_out+283
        move 01,g_in+235
        move 03,g_in+236
        setzm g_out+284
        aosa 01,03
        setom g_out+284
        movem 01,g_out+285
        movem 03,g_out+286
        move 01,g_in+237
        setzm g_out+287
        soja 01,compar49
        setom g_out+287
compar49:
        movem 01,g_out+288
        move 01,g_in+238
        move 03,g_in+239
        setzm g_out+289
        sosa 01,03
        setom g_out+289
        movem 01,g_out+290
        movem 03,g_out+291
        move 01,g_in+240
        setzm g_out+292
        aoja 01,compar50
        setom g_out+292
compar50:
        movem 01,g_out+293
        move 01,g_in+241
        move 03,g_in+242
        setzm g_out+294
        aosa 01,03
        setom g_out+294
        movem 01,g_out+295
        movem 03,g_out+296
        move 01,g_in+243
        setzm g_out+297
        soja 01,compar51
        setom g_out+297
compar51:
        movem 01,g_out+298
        move 01,g_in+244
        move 03,g_in+245
        setzm g_out+299
        sosa 01,03
        setom g_out+299
        movem 01,g_out+300
        movem 03,g_out+301
        move 01,g_in+246
        setzm g_out+302
        aoja 01,compar52
        setom g_out+302
compar52:
        movem 01,g_out+303
        move 01,g_in+247
        move 03,g_in+248
        setzm g_out+304
        aosa 01,03
        setom g_out+304
        movem 01,g_out+305
        movem 03,g_out+306
        move 01,g_in+249
        setzm g_out+307
        soja 01,compar53
        setom g_out+307
compar53:
        movem 01,g_out+308
        move 01,g_in+250
        move 03,g_in+251
        setzm g_out+309
        sosa 01,03
        setom g_out+309
        movem 01,g_out+310
        movem 03,g_out+311
        move 01,g_in+252
        setzm g_out+312
        aoja 01,compar54
        setom g_out+312
compar54:
        movem 01,g_out+313
        move 01,g_in+253
        move 03,g_in+254
        setzm g_out+314
        aosa 01,03
        setom g_out+314
        movem 01,g_out+315
        movem 03,g_out+316
        move 01,g_in+255
        setzm g_out+317
        soja 01,compar55
        setom g_out+317
compar55:
        movem 01,g_out+318
        move 01,g_in+256
        move 03,g_in+257
        setzm g_out+319
        sosa 01,03
        setom g_out+319
        movem 01,g_out+320
        movem 03,g_out+321
        move 0,g_in+258
        move 03,g_in+259
        setzm g_out+322
        aosa 0,03
        setom g_out+322
        movem 0,g_out+323
        movem 03,g_out+324
        move 01,g_in+260
        setzm g_out+325
        caige 01,05
        setom g_out+325
        move 01,g_in+261
        move 03,g_in+262
        setzm g_out+326
        camge 01,03
        setom g_out+326
        move 01,g_in+263
        setzm g_out+327
        caige 01,05
        setom g_out+327
        move 01,g_in+264
        move 03,g_in+265
        setzm g_out+328
        camge 01,03
        setom g_out+328
        move 01,g_in+266
        setzm g_out+329
        caige 01,05
        setom g_out+329
        move 01,g_in+267
        move 03,g_in+268
        setzm g_out+330
        camge 01,03
        setom g_out+330
        move 01,g_in+269
        move 03,g_in+270
        setzm g_out+331
        camge 01,03
        setom g_out+331
        move 01,g_in+271
        setzm g_out+332
        jumpge 01,compar56
        setom g_out+332
compar56:
        move 01,g_in+272
        move 03,g_in+273
        setzm g_out+333
        skipge 01,03
        setom g_out+333
        movem 01,g_out+334
        move 0,g_in+274
        move 03,g_in+275
        setzm g_out+335
        skipge 0,03
        setom g_out+335
        movem 0,g_out+336
        move 01,g_in+276
        setzm g_out+337
        jumpge 01,compar57
        setom g_out+337
compar57:
        move 01,g_in+277
        move 03,g_in+278
        setzm g_out+338
        skipge 01,03
        setom g_out+338
        movem 01,g_out+339
        move 0,g_in+279
        move 03,g_in+280
        setzm g_out+340
        skipge 0,03
        setom g_out+340
        movem 0,g_out+341
        move 01,g_in+281
        setzm g_out+342
        jumpge 01,compar58
        setom g_out+342
compar58:
        move 01,g_in+282
        move 03,g_in+283
        setzm g_out+343
        skipge 01,03
        setom g_out+343
        movem 01,g_out+344
        move 0,g_in+284
        move 03,g_in+285
        setzm g_out+345
        skipge 0,03
        setom g_out+345
        movem 0,g_out+346
        move 01,g_in+286
        setzm g_out+347
        aojge 01,compar59
        setom g_out+347
compar59:
        movem 01,g_out+348
        move 01,g_in+287
        move 03,g_in+288
        setzm g_out+349
        aosge 01,03
        setom g_out+349
        movem 01,g_out+350
        movem 03,g_out+351
        move 01,g_in+289
        setzm g_out+352
        sojge 01,compar60
        setom g_out+352
compar60:
        movem 01,g_out+353
        move 01,g_in+290
        move 03,g_in+291
        setzm g_out+354
        sosge 01,03
        setom g_out+354
        movem 01,g_out+355
        movem 03,g_out+356
        move 01,g_in+292
        setzm g_out+357
        aojge 01,compar61
        setom g_out+357
compar61:
        movem 01,g_out+358
        move 01,g_in+293
        move 03,g_in+294
        setzm g_out+359
        aosge 01,03
        setom g_out+359
        movem 01,g_out+360
        movem 03,g_out+361
        move 01,g_in+295
        setzm g_out+362
        sojge 01,compar62
        setom g_out+362
compar62:
        movem 01,g_out+363
        move 01,g_in+296
        move 03,g_in+297
        setzm g_out+364
        sosge 01,03
        setom g_out+364
        movem 01,g_out+365
        movem 03,g_out+366
        move 01,g_in+298
        setzm g_out+367
        aojge 01,compar63
        setom g_out+367
compar63:
        movem 01,g_out+368
        move 01,g_in+299
        move 03,g_in+300
        setzm g_out+369
        aosge 01,03
        setom g_out+369
        movem 01,g_out+370
        movem 03,g_out+371
        move 01,g_in+301
        setzm g_out+372
        sojge 01,compar64
        setom g_out+372
compar64:
        movem 01,g_out+373
        move 01,g_in+302
        move 03,g_in+303
        setzm g_out+374
        sosge 01,03
        setom g_out+374
        movem 01,g_out+375
        movem 03,g_out+376
        move 01,g_in+304
        setzm g_out+377
        aojge 01,compar65
        setom g_out+377
compar65:
        movem 01,g_out+378
        move 01,g_in+305
        move 03,g_in+306
        setzm g_out+379
        aosge 01,03
        setom g_out+379
        movem 01,g_out+380
        movem 03,g_out+381
        move 01,g_in+307
        setzm g_out+382
        sojge 01,compar66
        setom g_out+382
compar66:
        movem 01,g_out+383
        move 01,g_in+308
        move 03,g_in+309
        setzm g_out+384
        sosge 01,03
        setom g_out+384
        movem 01,g_out+385
        movem 03,g_out+386
        move 0,g_in+310
        move 03,g_in+311
        setzm g_out+387
        aosge 0,03
        setom g_out+387
        movem 0,g_out+388
        movem 03,g_out+389
        move 01,g_in+312
        setzm g_out+390
        cain 01,05
        setom g_out+390
        move 01,g_in+313
        move 03,g_in+314
        setzm g_out+391
        camn 01,03
        setom g_out+391
        move 01,g_in+315
        setzm g_out+392
        cain 01,05
        setom g_out+392
        move 01,g_in+316
        move 03,g_in+317
        setzm g_out+393
        camn 01,03
        setom g_out+393
        move 01,g_in+318
        setzm g_out+394
        cain 01,05
        setom g_out+394
        move 01,g_in+319
        move 03,g_in+320
        setzm g_out+395
        camn 01,03
        setom g_out+395
        move 01,g_in+321
        move 03,g_in+322
        setzm g_out+396
        camn 01,03
        setom g_out+396
        move 01,g_in+323
        setzm g_out+397
        jumpn 01,compar67
        setom g_out+397
compar67:
        move 01,g_in+324
        move 03,g_in+325
        setzm g_out+398
        skipn 01,03
        setom g_out+398
        movem 01,g_out+399
        move 0,g_in+326
        move 03,g_in+327
        setzm g_out+400
        skipn 0,03
        setom g_out+400
        movem 0,g_out+401
        move 01,g_in+328
        setzm g_out+402
        jumpn 01,compar68
        setom g_out+402
compar68:
        move 01,g_in+329
        move 03,g_in+330
        setzm g_out+403
        skipn 01,03
        setom g_out+403
        movem 01,g_out+404
        move 0,g_in+331
        move 03,g_in+332
        setzm g_out+405
        skipn 0,03
        setom g_out+405
        movem 0,g_out+406
        move 01,g_in+333
        setzm g_out+407
        jumpn 01,compar69
        setom g_out+407
compar69:
        move 01,g_in+334
        move 03,g_in+335
        setzm g_out+408
        skipn 01,03
        setom g_out+408
        movem 01,g_out+409
        move 0,g_in+336
        move 03,g_in+337
        setzm g_out+410
        skipn 0,03
        setom g_out+410
        movem 0,g_out+411
        move 01,g_in+338
        setzm g_out+412
        aojn 01,compar70
        setom g_out+412
compar70:
        movem 01,g_out+413
        move 01,g_in+339
        move 03,g_in+340
        setzm g_out+414
        aosn 01,03
        setom g_out+414
        movem 01,g_out+415
        movem 03,g_out+416
        move 01,g_in+341
        setzm g_out+417
        sojn 01,compar71
        setom g_out+417
compar71:
        movem 01,g_out+418
        move 01,g_in+342
        move 03,g_in+343
        setzm g_out+419
        sosn 01,03
        setom g_out+419
        movem 01,g_out+420
        movem 03,g_out+421
        move 01,g_in+344
        setzm g_out+422
        aojn 01,compar72
        setom g_out+422
compar72:
        movem 01,g_out+423
        move 01,g_in+345
        move 03,g_in+346
        setzm g_out+424
        aosn 01,03
        setom g_out+424
        movem 01,g_out+425
        movem 03,g_out+426
        move 01,g_in+347
        setzm g_out+427
        sojn 01,compar73
        setom g_out+427
compar73:
        movem 01,g_out+428
        move 01,g_in+348
        move 03,g_in+349
        setzm g_out+429
        sosn 01,03
        setom g_out+429
        movem 01,g_out+430
        movem 03,g_out+431
        move 01,g_in+350
        setzm g_out+432
        aojn 01,compar74
        setom g_out+432
compar74:
        movem 01,g_out+433
        move 01,g_in+351
        move 03,g_in+352
        setzm g_out+434
        aosn 01,03
        setom g_out+434
        movem 01,g_out+435
        movem 03,g_out+436
        move 01,g_in+353
        setzm g_out+437
        sojn 01,compar75
        setom g_out+437
compar75:
        movem 01,g_out+438
        move 01,g_in+354
        move 03,g_in+355
        setzm g_out+439
        sosn 01,03
        setom g_out+439
        movem 01,g_out+440
        movem 03,g_out+441
        move 01,g_in+356
        setzm g_out+442
        aojn 01,compar76
        setom g_out+442
compar76:
        movem 01,g_out+443
        move 01,g_in+357
        move 03,g_in+358
        setzm g_out+444
        aosn 01,03
        setom g_out+444
        movem 01,g_out+445
        movem 03,g_out+446
        move 01,g_in+359
        setzm g_out+447
        sojn 01,compar77
        setom g_out+447
compar77:
        movem 01,g_out+448
        move 01,g_in+360
        move 03,g_in+361
        setzm g_out+449
        sosn 01,03
        setom g_out+449
        movem 01,g_out+450
        movem 03,g_out+451
        move 0,g_in+362
        move 03,g_in+363
        setzm g_out+452
        aosn 0,03
        setom g_out+452
        movem 0,g_out+453
        movem 03,g_out+454
        move 01,g_in+364
        setzm g_out+455
        caig 01,05
        setom g_out+455
        move 01,g_in+365
        move 03,g_in+366
        setzm g_out+456
        camg 01,03
        setom g_out+456
        move 01,g_in+367
        setzm g_out+457
        caig 01,05
        setom g_out+457
        move 01,g_in+368
        move 03,g_in+369
        setzm g_out+458
        camg 01,03
        setom g_out+458
        move 01,g_in+370
        setzm g_out+459
        caig 01,05
        setom g_out+459
        move 01,g_in+371
        move 03,g_in+372
        setzm g_out+460
        camg 01,03
        setom g_out+460
        move 01,g_in+373
        move 03,g_in+374
        setzm g_out+461
        camg 01,03
        setom g_out+461
        move 01,g_in+375
        setzm g_out+462
        jumpg 01,compar78
        setom g_out+462
compar78:
        move 01,g_in+376
        move 03,g_in+377
        setzm g_out+463
        skipg 01,03
        setom g_out+463
        movem 01,g_out+464
        move 0,g_in+378
        move 03,g_in+379
        setzm g_out+465
        skipg 0,03
        setom g_out+465
        movem 0,g_out+466
        move 01,g_in+380
        setzm g_out+467
        jumpg 01,compar79
        setom g_out+467
compar79:
        move 01,g_in+381
        move 03,g_in+382
        setzm g_out+468
        skipg 01,03
        setom g_out+468
        movem 01,g_out+469
        move 0,g_in+383
        move 03,g_in+384
        setzm g_out+470
        skipg 0,03
        setom g_out+470
        movem 0,g_out+471
        move 01,g_in+385
        setzm g_out+472
        jumpg 01,compar80
        setom g_out+472
compar80:
        move 01,g_in+386
        move 03,g_in+387
        setzm g_out+473
        skipg 01,03
        setom g_out+473
        movem 01,g_out+474
        move 0,g_in+388
        move 03,g_in+389
        setzm g_out+475
        skipg 0,03
        setom g_out+475
        movem 0,g_out+476
        move 01,g_in+390
        setzm g_out+477
        aojg 01,compar81
        setom g_out+477
compar81:
        movem 01,g_out+478
        move 01,g_in+391
        move 03,g_in+392
        setzm g_out+479
        aosg 01,03
        setom g_out+479
        movem 01,g_out+480
        movem 03,g_out+481
        move 01,g_in+393
        setzm g_out+482
        sojg 01,compar82
        setom g_out+482
compar82:
        movem 01,g_out+483
        move 01,g_in+394
        move 03,g_in+395
        setzm g_out+484
        sosg 01,03
        setom g_out+484
        movem 01,g_out+485
        movem 03,g_out+486
        move 01,g_in+396
        setzm g_out+487
        aojg 01,compar83
        setom g_out+487
compar83:
        movem 01,g_out+488
        move 01,g_in+397
        move 03,g_in+398
        setzm g_out+489
        aosg 01,03
        setom g_out+489
        movem 01,g_out+490
        movem 03,g_out+491
        move 01,g_in+399
        setzm g_out+492
        sojg 01,compar84
        setom g_out+492
compar84:
        movem 01,g_out+493
        move 01,g_in+400
        move 03,g_in+401
        setzm g_out+494
        sosg 01,03
        setom g_out+494
        movem 01,g_out+495
        movem 03,g_out+496
        move 01,g_in+402
        setzm g_out+497
        aojg 01,compar85
        setom g_out+497
compar85:
        movem 01,g_out+498
        move 01,g_in+403
        move 03,g_in+404
        setzm g_out+499
        aosg 01,03
        setom g_out+499
        movem 01,g_out+500
        movem 03,g_out+501
        move 01,g_in+405
        setzm g_out+502
        sojg 01,compar86
        setom g_out+502
compar86:
        movem 01,g_out+503
        move 01,g_in+406
        move 03,g_in+407
        setzm g_out+504
        sosg 01,03
        setom g_out+504
        movem 01,g_out+505
        movem 03,g_out+506
        move 01,g_in+408
        setzm g_out+507
        aojg 01,compar87
        setom g_out+507
compar87:
        movem 01,g_out+508
        move 01,g_in+409
        move 03,g_in+410
        setzm g_out+509
        aosg 01,03
        setom g_out+509
        movem 01,g_out+510
        movem 03,g_out+511
        move 01,g_in+411
        setzm g_out+512
        sojg 01,compar88
        setom g_out+512
compar88:
        movem 01,g_out+513
        move 01,g_in+412
        move 03,g_in+413
        setzm g_out+514
        sosg 01,03
        setom g_out+514
        movem 01,g_out+515
        movem 03,g_out+516
        move 0,g_in+414
        move 03,g_in+415
        setzm g_out+517
        aosg 0,03
        setom g_out+517
        movem 0,g_out+518
        movem 03,g_out+519
    }
#endif
    for (i = 0; i < 520; i++) {
        if (out[i] != want[i]) return i + 1;
    }
    return 0;
}
