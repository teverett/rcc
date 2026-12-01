// PDP-1 one-channel sequence break control, run on open-simh's pdp1 with the sequence break
// system enabled: esm turns it on (cks IO bit 6, 04000, becomes one), lsm turns it off again and
// cbs clears its control flip-flops. Result = bit after esm + 2 * bit after lsm.
// SIMH: set cpu sbs
// EXPECT_WORDS: 600006 004000 000000 720055 720033 720054 720056 320005 200005 020004
// EXPECT_WORDS: 640100 700001
// EXPECT_REG: AC 000001
// EXPECT_REG: SBON 0
int r;
int main() {
#if defined(__PDP1__)
    asm {
        jmp sb_go
sb_bit: 04000
sb_t:   0
sb_go:  esm
        cks
        lsm
        cbs
        dio sb_t
        lac sb_t
        and sb_bit
        sza
        law 1
        dac G_r
        cks
        dio sb_t
        lac sb_t
        and sb_bit
        sza
        law 2
        add G_r
        dac G_r
    }
#endif
    return r;
}
