// PDP-7 jmp, jms (the return address goes to the subroutine's first word, `jmp i` returns),
// isz (skips when the count reaches zero), sad (skips when AC differs) and xct, run on open-simh's
// pdp7. 0220 counts loop passes of isz from -3; 0222 = 1 + 2 from two calls to mc_sub; 0223 = 1
// only when sad did not skip on equal values, 0224 = 0 when it skipped on different ones; xct
// runs the `law 7` stored at mc_x.
// EXPECT_WORDS: 140220 777775 040221 440221
// EXPECT_REG: 220 000002
// EXPECT_REG: 222 000003
// EXPECT_REG: 223 000001
// EXPECT_REG: 224 000000
// EXPECT_REG: AC 760007
int r;
int main() {
#if defined(__PDP7__)
    asm {
        dzm 0220
        law 017775
        dac 0221
mc_lp:  isz 0221
        jmp mc_ct
        jmp mc_dn
mc_ct:  isz 0220
        jmp mc_lp
mc_sub: 0
        tad 0222
        dac 0222
        jmp i mc_sub
mc_x:   law 7
mc_dn:  dzm 0222
        cla
        tad mc_one
        jms mc_sub
        cla
        tad mc_two
        jms mc_sub
        dzm 0223
        dzm 0224
        lac mc_two
        sad mc_two
        isz 0223
        sad mc_one
        isz 0224
        xct mc_x
        dac G_r
        jmp mc_end
mc_one: 1
mc_two: 2
mc_end: nop
    }
#endif
    return r;
}
