// PDP-1 jmp, jsp and xct, direct and indirect, run on open-simh's pdp1. jsp leaves the return
// address in AC, which the subroutine stores into its own exit jmp with dap; xct runs a law held
// in memory.
// EXPECT_WORDS: 600014 000016 000011 700040 000006 000000 260013 440010 600000 610004
// EXPECT_WORDS: 760400 620011 630005 100006 400010 240010 110007 400010
// EXPECT_REG: AC 000102
int r;
int main() {
#if defined(__PDP1__)
    asm {
        jmp ct_go
ct_pj:  ct_a
ct_ps:  ct_sub
ct_ins: law 040
ct_pi:  ct_ins
ct_n:   0
ct_sub: dap ct_ret
        idx ct_n
ct_ret: jmp 0
ct_go:  jmp i ct_pj
        hlt
ct_a:   jsp ct_sub
        jsp i ct_ps
        xct ct_ins
        add ct_n
        dac ct_n
        xct i ct_pi
        add ct_n
        dac G_r
    }
#endif
    return r;
}
