// PDP-7 Type 177 EAE setup instructions, run on open-simh's pdp7 (EAE fitted). Cell 0300 holds
// 760000 (law 0), so `law N` then `xor 0300` leaves N. 0301 = lmq, ecla, lacq of 025; 0302 =
// that MQ after cmq; 0303 = MQ after clq; 0304 = 060 omq 7; 0305 = abs of one's complement -5
// (777772); 0306/0307 = gsm of 777772 (magnitude, sign in the link); 0310 = the setup
// microprogram `eae 012000` (clear MQ, OR AC into MQ: lmq) read back; 0311 = lacs after a 3-step
// shift (the step counter counts up to zero); 0312 = osc on 000070 after that.
// EXPECT_WORDS: 760000 040300 760025 240300 652000 641000 641002 040301
// EXPECT_WORDS: 640004 641002 040302 650000 641002 040303
// EXPECT_WORDS: 760007 240300 652000 760060 240300 640002 040304
// EXPECT_WORDS: 777772 644000 040305 777772 664000 040306 750010 040307
// EXPECT_WORDS: 760011 240300 650000 652000 641000 641002 040310
// EXPECT_WORDS: 744000 640503 641001 040311 760070 240300 640001 040312
// EXPECT_REG: 301 000025
// EXPECT_REG: 302 777752
// EXPECT_REG: 303 000000
// EXPECT_REG: 304 000067
// EXPECT_REG: 305 000005
// EXPECT_REG: 306 000005
// EXPECT_REG: 307 000001
// EXPECT_REG: 310 000011
// EXPECT_REG: 311 000000
// EXPECT_REG: 312 000070
int main() {
#if defined(__PDP7__)
    asm {
        law 0
        dac 0300
        law 025
        xor 0300
        lmq
        ecla
        lacq
        dac 0301
        cmq
        lacq
        dac 0302
        clq
        lacq
        dac 0303
        law 7
        xor 0300
        lmq
        law 060
        xor 0300
        omq
        dac 0304
        law 017772
        abs
        dac 0305
        law 017772
        gsm
        dac 0306
        glk
        dac 0307
        law 011
        xor 0300
        clq
        eae 012000
        ecla
        lacq
        dac 0310
        cll
        lrs 3
        lacs
        dac 0311
        law 070
        xor 0300
        osc
        dac 0312
    }
#endif
    return 0;
}
