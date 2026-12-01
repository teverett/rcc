// PDP-1 sad (skip if AC differs from Y) and sas (skip if AC is the same as Y), direct and indirect,
// each both skipping and not skipping, run on open-simh's pdp1. A wrong decision halts early with
// AC = 7 instead of reaching the final law.
// EXPECT_WORDS: 600007 000007 000011 000004 700007 520004 760400 500005 760400 500004
// EXPECT_WORDS: 600017 760400 520005 600022 760400 530006 760400 510006 700077
// EXPECT_REG: AC 000077
int r;
int main() {
#if defined(__PDP1__)
    asm {
        jmp sc_go
sc_x:   7
sc_y:   9
sc_px:  sc_x
sc_go:  law 7
        sas sc_x
        hlt
        sad sc_y
        hlt
        sad sc_x
        jmp sc_1
        hlt
sc_1:   sas sc_y
        jmp sc_2
        hlt
sc_2:   sas i sc_px
        hlt
        sad i sc_px
        law 077
        dac G_r
    }
#endif
    return r;
}
