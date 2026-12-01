// PDP-7 real time clock, run on open-simh's pdp7. Location 7 is preset to -1 and the clock is
// enabled with clon; the next tick overflows it to 0 and sets the clock flag, which clsf polls
// (0420 = 1 once it skipped; 0421 bounds the wait at 8192 polls). After clof, clsf no longer
// skips (0422 = 1) and location 7 stays 0 (0423).
// EXPECT_WORDS: 703302 750001 040007 140420 760000 040421 700044 700001
// EXPECT_WORDS: 700004 140422 700001 440422 200007 040423
// EXPECT_REG: 420 000001
// EXPECT_REG: 422 000001
// EXPECT_REG: 423 000000
int main() {
#if defined(__PDP7__)
    asm {
        caf
        clc
        dac 7
        dzm 0420
        law 0
        dac 0421
        clon
ck_lp:  clsf
        jmp ck_no
        jmp ck_ok
ck_no:  isz 0421
        jmp ck_lp
        jmp ck_out
ck_ok:  isz 0420
ck_out: clof
        dzm 0422
        clsf
        isz 0422
        lac 7
        dac 0423
    }
#endif
    return 0;
}
