// PDP-7 tad (two's complement), add (one's complement, end-around carry), xor and and, run on
// open-simh's pdp7. Cell 0210 holds 760000 (law 0), so `law N` then `xor 0210` leaves N.
// 0213 = 5 + 7; 0214 = the link after 760000 + 760000 carries out of bit 0; 0215 = -1 + 5 in
// one's complement (4, where tad would give 3); 0216 = 7 & 014; 0217 = 7 ^ 5.
// EXPECT_WORDS: 760000 040210 760005 240210 040211 760007 240210 040212
// EXPECT_WORDS: 750000 744000 200211 340212 040213
// EXPECT_WORDS: 744000 200210 340210 750010 040214
// EXPECT_WORDS: 777776 300211 040215
// EXPECT_WORDS: 200212 500213 040216 200212 240211 040217
// EXPECT_REG: 211 000005
// EXPECT_REG: 212 000007
// EXPECT_REG: 213 000014
// EXPECT_REG: 214 000001
// EXPECT_REG: 215 000004
// EXPECT_REG: 216 000004
// EXPECT_REG: 217 000002
int main() {
#if defined(__PDP7__)
    asm {
        law 0
        dac 0210
        law 5
        xor 0210
        dac 0211
        law 7
        xor 0210
        dac 0212
        cla
        cll
        lac 0211
        tad 0212
        dac 0213
        cll
        lac 0210
        tad 0210
        glk
        dac 0214
        law 017776
        add 0211
        dac 0215
        lac 0212
        and 0213
        dac 0216
        lac 0212
        xor 0211
        dac 0217
    }
#endif
    return 0;
}
