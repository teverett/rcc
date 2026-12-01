// PDP-7 Type 177 EAE shifts and normalize, run on open-simh's pdp7 (EAE fitted, switches 123456).
// 0320/0321 = AC, MQ after lrs 1 of AC=3, MQ=0; 0322 = AC after lls 2 of AC=MQ=400000 (lacq
// copied MQ); 0323 = als 3 of 6 with L=1 (the link fills AC17); 0324 = lrss 2 of 777770 (sign
// fill); 0325 = MQ after llss 1 of AC=400000 (cla stl rar), MQ=0 (the sign, moved to the link,
// fills MQ17); 0326 = alss 1 of 777776; 0327 = clls 1 (clear AC, then lls) with MQ=400000; 0330 =
// norm of 000001; 0331/0332 = the handbook's EAE example 1, "CLL, CLQ V LRS 11, OMQ", swapping
// the halves of 123456; 0333 = norms of 777776.
// EXPECT_WORDS: 760000 040300 760003 240300 744000 650000 640501 040320 641002 040321
// EXPECT_WORDS: 744000 640602 040322 760006 240300 744002 640703 040323
// EXPECT_WORDS: 777770 650000 660502 040324 750000 744002 740020 650000 660601 641002 040325
// EXPECT_WORDS: 777776 660701 040326 750000 744002 740020 652000 744000 641601 040327
// EXPECT_WORDS: 760001 240300 744000 650000 640444 040330
// EXPECT_WORDS: 750004 744000 650511 640002 040331 750004 040332
// EXPECT_WORDS: 777776 650000 660444 040333
// SIMH: d sr 123456
// EXPECT_REG: 320 000001
// EXPECT_REG: 321 400000
// EXPECT_REG: 322 000002
// EXPECT_REG: 323 000067
// EXPECT_REG: 324 777776
// EXPECT_REG: 325 000001
// EXPECT_REG: 326 777775
// EXPECT_REG: 327 000001
// EXPECT_REG: 330 200000
// EXPECT_REG: 331 456123
// EXPECT_REG: 332 123456
// EXPECT_REG: 333 400000
int main() {
#if defined(__PDP7__)
    asm {
        law 0
        dac 0300
        law 3
        xor 0300
        cll
        clq
        lrs 1
        dac 0320
        lacq
        dac 0321
        cll
        lls 2
        dac 0322
        law 6
        xor 0300
        stl
        als 3
        dac 0323
        law 017770
        clq
        lrss 2
        dac 0324
        cla
        stl
        rar
        clq
        llss 1
        lacq
        dac 0325
        law 017776
        alss 1
        dac 0326
        cla
        stl
        rar
        lmq
        cll
        clls 1
        dac 0327
        law 1
        xor 0300
        cll
        clq
        norm
        dac 0330
        las
        cll
        clq lrs 011
        omq
        dac 0331
        las
        dac 0332
        law 017776
        clq
        norms
        dac 0333
    }
#endif
    return 0;
}
