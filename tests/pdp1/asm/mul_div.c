// PDP-1 Type 10 automatic multiply/divide (mul/div), direct and indirect, run on open-simh's pdp1
// with the option selected. mul leaves the product's magnitude in AC bits 1-17 and IO bits 0-16
// (10*3 = 30 gives IO = 074); div takes the dividend in the same form, leaves the quotient in AC
// and the remainder in IO, and skips the next instruction unless it overflows. 30/7 = 4 r 2 and
// 30/3 = 10 r 0; result = 4*0100 + 2*010 + 10, with IO left holding the final mul's 074.
// SIMH: set cpu mdv
// EXPECT_WORDS: 600015 000012 000003 000007 000005 000006 000000 000000 000000 000000
// EXPECT_WORDS: 200004 540005 320011 560006 760400 240012 320013 760200 220011 570007
// EXPECT_WORDS: 760400 240014 200004 550007 200012 661077 240012 200013 661007 400012
// EXPECT_WORDS: 400014
// EXPECT_REG: AC 000432
// EXPECT_REG: IO 000074
int r;
int main() {
#if defined(__PDP1__)
    asm {
        jmp md_go
md_a:   10
md_b:   3
md_c:   7
md_pb:  md_b
md_pc:  md_c
md_p:   0
md_q1:  0
md_r1:  0
md_q2:  0
md_go:  lac md_a
        mul md_b
        dio md_p
        div md_c
        hlt
        dac md_q1
        dio md_r1
        cla
        lio md_p
        div i md_pb
        hlt
        dac md_q2
        lac md_a
        mul i md_pb
        lac md_q1
        ral 6
        dac md_q1
        lac md_r1
        ral 3
        add md_q1
        add md_q2
        dac G_r
    }
#endif
    return r;
}
