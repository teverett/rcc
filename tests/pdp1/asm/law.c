// PDP-1 law N (AC = N) and law i N (AC = -N, the handbook's "law-N", code 71), including the
// largest N, run on open-simh's pdp1: 07777 + 5 - 3.
// EXPECT_WORDS: 700005 240010 707777 400010 600012 000000 000000 240011 710003 400011
// EXPECT_REG: AC 010001
int r;
int main() {
#if defined(__PDP1__)
    asm {
        law 5
        dac lw_b
        law 07777
        add lw_b
        jmp lw_go
lw_b:   0
lw_t:   0
lw_go:  dac lw_t
        law i 3
        add lw_t
        dac G_r
    }
#endif
    return r;
}
