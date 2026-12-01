// PDP-7 Type 177 EAE multiply and divide, run on open-simh's pdp7 (EAE fitted). The multiplier or
// divisor is the word after the instruction. Signed operands are one's complement, the divisor or
// multiplicand a magnitude with its sign in the link (gsm sets that up), as the handbook's EAE
// examples 4 and 5 do. Cell 0300 holds 760000, so `law N` then `xor 0300` leaves N.
// 0340/0341 = AC, MQ of 7 mul 6; 0342 = AC of 400000 mul 2; 0343 = the handbook's EAE example 3,
// "MUL -17" (3 steps) of 5 by 071 then "LLS +3" (000435); 0344 = MQ of -3 muls 5 (-15, 777760);
// 0346/0347 = remainder, quotient of 100 idiv 7; 0350/0351 = the same through div of AC:MQ =
// 0:100; 0352/0353 = divs of AC:MQ = -100 by 7 (remainder -2, quotient -14); 0354/0355 = idivs of
// -100 by 7; 0356 = MQ of the fraction 1 frdiv 2; 0357/0360 = MQ, AC of
// -1 frdivs 4: with the AC sign set, the cleared MQ is complemented before dividing ("If the EAE
// AC sign is 1, the MQ is complemented prior to starting the division"), so 000001:777777 / 4
// gives quotient 377777 and remainder 3, both complemented for the negative sign.
// EXPECT_WORDS: 760007 240300 744000 653122 000006 040340 641002 040341
// EXPECT_WORDS: 750000 744002 740020 653122 000002 040342
// EXPECT_WORDS: 760005 240300 744000 653103 000071 640603 040343
// EXPECT_WORDS: 760005 240300 664000 050040 777774 657122 000000 641002 040344
// EXPECT_WORDS: 760144 240300 744000 653323 000007 040346 641002 040347
// EXPECT_WORDS: 760144 240300 652000 750000 744000 640323 000007 040350 641002 040351
// EXPECT_WORDS: 760144 240300 740001 652000 750001 744000 644323 000007 040352 641002 040353
// EXPECT_WORDS: 760144 240300 740001 744000 657323 000007 040354 641002 040355
// EXPECT_WORDS: 760001 240300 744000 650323 000002 641002 040356
// EXPECT_WORDS: 777776 744000 654323 000004 040360 641002 040357
// EXPECT_REG: 340 000000
// EXPECT_REG: 341 000052
// EXPECT_REG: 342 000001
// EXPECT_REG: 343 000435
// EXPECT_REG: 344 777760
// EXPECT_REG: 346 000002
// EXPECT_REG: 347 000016
// EXPECT_REG: 350 000002
// EXPECT_REG: 351 000016
// EXPECT_REG: 352 777775
// EXPECT_REG: 353 777761
// EXPECT_REG: 354 777775
// EXPECT_REG: 355 777761
// EXPECT_REG: 356 400000
// EXPECT_REG: 357 400000
// EXPECT_REG: 360 777774
int main() {
#if defined(__PDP7__)
    asm {
        law 0
        dac 0300
        law 7
        xor 0300
        cll
        mul
        6
        dac 0340
        lacq
        dac 0341
        cla
        stl
        rar
        mul
        2
        dac 0342
        law 5
        xor 0300
        cll
        mul -017
        071
        lls +3
        dac 0343
        law 5
        xor 0300
        gsm
        dac md_y
        law 017774
        muls
md_y:   0
        lacq
        dac 0344
        law 0144
        xor 0300
        cll
        idiv
        7
        dac 0346
        lacq
        dac 0347
        law 0144
        xor 0300
        lmq
        cla
        cll
        div
        7
        dac 0350
        lacq
        dac 0351
        law 0144
        xor 0300
        cma
        lmq
        clc
        cll
        divs
        7
        dac 0352
        lacq
        dac 0353
        law 0144
        xor 0300
        cma
        cll
        idivs
        7
        dac 0354
        lacq
        dac 0355
        law 1
        xor 0300
        cll
        frdiv
        2
        lacq
        dac 0356
        law 017776
        cll
        frdivs
        4
        dac 0360
        lacq
        dac 0357
    }
#endif
    return 0;
}
