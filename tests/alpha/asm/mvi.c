// Alpha MVI multimedia instructions.
// Assembled through an asm block; the linked image must contain these instruction
// words in order (expected values from tests/isa/alpha.txt).
// EXPECT_WORDS: 0x70220623 0x70220703 0x703FF703 0x70220723 0x703FF723 0x70220743
// EXPECT_WORDS: 0x703FF743 0x70220763 0x703FF763 0x70220783 0x703FF783 0x702207A3
// EXPECT_WORDS: 0x703FF7A3 0x702207C3 0x703FF7C3 0x702207E3 0x703FF7E3 0x73E20683
// EXPECT_WORDS: 0x73E206A3 0x73E206C3 0x73E206E3
int main() {
#if defined(__alpha__)
    asm {
        perr t0,t1,t2
        minsb8 t0,t1,t2
        minsb8 t0,255,t2
        minsw4 t0,t1,t2
        minsw4 t0,255,t2
        minub8 t0,t1,t2
        minub8 t0,255,t2
        minuw4 t0,t1,t2
        minuw4 t0,255,t2
        maxub8 t0,t1,t2
        maxub8 t0,255,t2
        maxuw4 t0,t1,t2
        maxuw4 t0,255,t2
        maxsb8 t0,t1,t2
        maxsb8 t0,255,t2
        maxsw4 t0,t1,t2
        maxsw4 t0,255,t2
        unpkbw t1,t2
        unpkbl t1,t2
        pkwb t1,t2
        pklb t1,t2
    }
#endif
    return 0;
}
