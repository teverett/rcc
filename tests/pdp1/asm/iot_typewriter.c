// PDP-1 typewriter output and check status, run on open-simh's pdp1: tyo i (with in-out wait),
// tyo with control bit 6 (no wait, completion pulse expected) followed by `iot i` (wait only), and
// cks, whose IO bit 2 (0100000) says the typewriter is free. The characters are FIO-DEC concise
// codes: 051 'r', 063 'c', 063 'c'.
// EXPECT_WORDS: 600010 000051 000063 100000 000000 220004 730003 220005 724003 730000
// EXPECT_WORDS: 220005 730003 720033 320007 200007 020006 640100 700001
// EXPECT_TTY: rcc
// EXPECT_REG: AC 000001
int r;
int main() {
#if defined(__PDP1__)
    asm {
        jmp ty_go
ty_r:   051
ty_c:   063
ty_bit: 0100000
ty_t:   0
ty_go:  lio ty_r
        tyo i
        lio ty_c
        tyo 04000
        iot i
        lio ty_c
        tyo i
        cks
        dio ty_t
        lac ty_t
        and ty_bit
        sza
        law 1
        dac G_r
    }
#endif
    return r;
}
