// Microprograms without a mnemonic through `opr`, `eae` and the setup bits of EAE commands, run
// on open-simh's pdp7. `opr 014002` is cla cll cml; `eae 011000` clears MQ and AC; `clq lrs 011`
// is the handbook's "CLQ V LRS 11"; `ecla lls 2` is clls 2. 0450 = the link after opr
// 014002 (glk); 0451 =
// AC after eae 011000 from -1; 0452 = MQ after that; 0453 = ecla lls 2 with MQ=200000.
// EXPECT_WORDS: 754002 750010 040450 750001 651000 040451 641002 040452
// EXPECT_WORDS: 750000 744002 740020 740020 652000 641602 040453
// EXPECT_REG: 450 000001
// EXPECT_REG: 451 000000
// EXPECT_REG: 452 000000
// EXPECT_REG: 453 000001
int main() {
#if defined(__PDP7__)
    asm {
        opr 014002
        glk
        dac 0450
        clc
        eae 011000
        dac 0451
        lacq
        dac 0452
        cla
        stl
        rar
        rar
        lmq
        ecla lls 2
        dac 0453
    }
#endif
    return 0;
}
