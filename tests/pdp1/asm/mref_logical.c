// PDP-1 logical memory-reference instructions (and/ior/xor), direct and indirect, run on
// open-simh's pdp1: r = ((0707070 & 0770077) | 0000700) ^ 0000017, the second half through
// pointer cells (and 0770077, ior 0700, xor 017 twice).
// EXPECT_WORDS: 600014 707070 770077 000700 000017 000005 000006 000007 000000 200004
// EXPECT_WORDS: 020005 040006 060007 240013 030010 050011 070012 060007
// EXPECT_REG: AC 700767
int r;
int main() {
#if defined(__PDP1__)
    asm {
        jmp lg_go
lg_a:   0707070
lg_b:   0770077
lg_c:   0000700
lg_d:   0000017
lg_pb:  lg_b
lg_pc:  lg_c
lg_pd:  lg_d
lg_t:   0
lg_go:  lac lg_a
        and lg_b
        ior lg_c
        xor lg_d
        dac lg_t
        and i lg_pb
        ior i lg_pc
        xor i lg_pd
        xor lg_d
        dac G_r
    }
#endif
    return r;
}
