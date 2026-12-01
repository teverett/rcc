// PDP-7 operate group 1, run on open-simh's pdp7 with the ACCUMULATOR switches set to 123456.
// 0230 = cla cll cma; 0231 = clc, cml, glk (the link set by cml, rotated into AC17); 0232/0233 =
// AC and link after cml cma from AC=0, L=0; 0234 = 1 rotated by ral then rtl; 0235 = that rotated
// back by rar then rtr; 0236/0237 = two rar from 1 (the 1 passes through the link into AC0);
// 0240 = rcl (clears the link first) on 200000 with L=1; 0241 = rcr on 400000 with L=1; 0242 =
// stl then glk; 0243 = las; 0244 = law 1 then oas; 0245 = an explicit `opr` microprogram, then
// nop, opr, lat (= las) and ccl (= stl).
// EXPECT_WORDS: 754001 040230 750001 740002 750010 040231
// EXPECT_WORDS: 754000 740003 040232 750010 040233
// EXPECT_WORDS: 740010 742010 040234 740020 742020 040235
// EXPECT_WORDS: 740020 040236 740020 040237
// EXPECT_WORDS: 740020 744002 744010 040240 744002 744020 040241
// EXPECT_WORDS: 744002 750010 040242 750004 040243 760001 740004 040244
// EXPECT_WORDS: 754001 740000 740000 750004 744002 040245
// SIMH: d sr 123456
// EXPECT_REG: 230 777777
// EXPECT_REG: 231 000001
// EXPECT_REG: 232 777777
// EXPECT_REG: 233 000001
// EXPECT_REG: 234 000010
// EXPECT_REG: 235 000001
// EXPECT_REG: 236 000000
// EXPECT_REG: 237 400000
// EXPECT_REG: 240 400000
// EXPECT_REG: 241 200000
// EXPECT_REG: 242 000001
// EXPECT_REG: 243 123456
// EXPECT_REG: 244 763457
// EXPECT_REG: 245 123456
int main() {
#if defined(__PDP7__)
    asm {
        cla cll cma
        dac 0230
        clc
        cml
        glk
        dac 0231
        cla cll
        cml cma
        dac 0232
        glk
        dac 0233
        ral
        rtl
        dac 0234
        rar
        rtr
        dac 0235
        rar
        dac 0236
        rar
        dac 0237
        rar
        stl
        rcl
        dac 0240
        stl
        rcr
        dac 0241
        stl
        glk
        dac 0242
        las
        dac 0243
        law 1
        oas
        dac 0244
        opr 014001
        nop
        opr
        lat
        ccl
        dac 0245
    }
#endif
    return 0;
}
