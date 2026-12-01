// PDP-1 skip group (sza/spa/sma/szo/spi/szf/szs/skp), each both skipping and not skipping, with
// `i` reversing the sense and several members OR'd into one instruction, run on open-simh's pdp1
// with sense switches 1 and 3 on (SS = 050). The block sets program flags 2 and 5 (PF = 022) and
// sets the overflow flip-flop by adding 0377777 to itself. A wrong decision halts early instead of
// reaching the final law; szo also clears the overflow flip-flop.
// SIMH: d ss 50
// EXPECT_WORDS: 600006 400000 377777 760012 760015 200005 400005 700001 640100 600016
// EXPECT_WORDS: 760400 760200 640100 760400 700002 640200 760400 640400 600027 760400
// EXPECT_WORDS: 710003 640400 760400 640200 600035 760400 641000 600040 760400 641000
// EXPECT_WORDS: 760400 220004 642000 600046 760400 764000 642000 760400 640020 760400
// EXPECT_WORDS: 640010 600056 760400 640070 600061 760400 640001 760400 640002 600066
// EXPECT_WORDS: 760400 640007 600071 760400 650100 760400 650030 760400 650005 760400
// EXPECT_WORDS: 652000 600102 760400 760200 640500 760400 700001 640500 600111 760400
// EXPECT_WORDS: 650000 760400 640000 600116 760400 640100 600121 760400 640021 760400
// EXPECT_WORDS: 700123
// EXPECT_REG: AC 000123
// EXPECT_REG: OV 0
// EXPECT_REG: PF 022
int r;
int main() {
#if defined(__PDP1__)
    asm {
        jmp sk_go
sk_neg: 0400000
sk_big: 0377777
sk_go:  stf 2
        stf 5
        lac sk_big
        add sk_big
        law 1
        sza
        jmp sk_1
        hlt
sk_1:   cla
        sza
        hlt
        law 2
        spa
        hlt
        sma
        jmp sk_2
        hlt
sk_2:   law i 3
        sma
        hlt
        spa
        jmp sk_3
        hlt
sk_3:   szo
        jmp sk_4
        hlt
sk_4:   szo
        hlt
        lio sk_neg
        spi
        jmp sk_5
        hlt
sk_5:   cli
        spi
        hlt
        szs 2
        hlt
        szs 1
        jmp sk_6
        hlt
sk_6:   szs 7
        jmp sk_7
        hlt
sk_7:   szf 1
        hlt
        szf 2
        jmp sk_8
        hlt
sk_8:   szf 7
        jmp sk_9
        hlt
sk_9:   sza i
        hlt
        szs i 3
        hlt
        szf i 5
        hlt
        spi i
        jmp sk_10
        hlt
sk_10:  cla
        sza sma
        hlt
        law 1
        sza sma
        jmp sk_11
        hlt
sk_11:  skp i
        hlt
        skp
        jmp sk_12
        hlt
sk_12:  skp 0100
        jmp sk_13
        hlt
sk_13:  szs 2 szf 1
        hlt
        law 0123
        dac G_r
    }
#endif
    return r;
}
