// PDP-7 cal (= jms 20: the return address goes to 020, execution continues at 021), cal i (= jms
// i 20) and PDP-7 Unix's sys (= cal i, the address naming the call), run on open-simh's pdp7.
// The program stores `jmp cs_h1` at 021; cs_h1 counts the cal in 0225, points 020 at cs_h2 and
// returns. cs_h2 then serves cal i and sys: it counts each entry in 0226 and returns through its
// own first word.
// EXPECT_WORDS: 000000 020000 020016
// EXPECT_REG: 225 000001
// EXPECT_REG: 226 000002
// EXPECT_REG: AC 000003
int r;
int main() {
#if defined(__PDP7__)
    asm {
        lac cs_j
        dac 021
        dzm 0225
        dzm 0226
        cal
        cal i
        sys exit
        lac 0226
        tad 0225
        dac G_r
        jmp cs_end
cs_j:   jmp cs_h1
cs_h1:  lac 020
        dac cs_rt
        isz 0225
        law cs_h2
        dac 020
        jmp i cs_rt
cs_rt:  0
cs_h2:  0
        isz 0226
        jmp i cs_h2
cs_end: nop
    }
#endif
    return r;
}
