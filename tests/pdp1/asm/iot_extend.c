// PDP-1 Type 15 memory extension: eem enters extend mode, where `cla lap` reports it in AC bit 1
// (0200000) next to the program counter, and lem leaves it again, run on open-simh's pdp1.
// EXPECT_WORDS: 600005 200000 724074 760300 720074 020004 640100 700001
// EXPECT_REG: AC 000001
// EXPECT_REG: EXTM 0
int r;
int main() {
#if defined(__PDP1__)
    asm {
        jmp ex_go
ex_bit: 0200000
ex_go:  eem
        cla lap
        lem
        and ex_bit
        sza
        law 1
        dac G_r
    }
#endif
    return r;
}
