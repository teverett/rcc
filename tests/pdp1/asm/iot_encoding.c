// PDP-1 IOT encodings with no observable effect on open-simh's pdp1 (it has no Type 30 display,
// and the other words select devices or control bits): dpy, raw iot with and without wait, every
// named standard IOT with and without `i`, and control bits 6-11. Compared against the handbook's
// octal codes only.
// EXPECT_WORDS: 600034 720007 730007 720000 730000 720175 720001 730001 724001 720002
// EXPECT_WORDS: 730002 720030 720005 730005 720006 720003 720004 720033 727733 720054
// EXPECT_WORDS: 720055 720056 720074 724074 734074
int main() {
#if defined(__PDP1__)
    asm {
        jmp ie_end
        dpy
        dpy i
        iot
        iot i
        iot 0175
        rpa
        rpa i
        rpa 04000
        rpb
        rpb i
        rrb
        ppa
        ppa i
        ppb
        tyo
        tyi
        cks
        cks 07700
        lsm
        esm
        cbs
        lem
        eem
        eem i
ie_end:
    }
#endif
    return 0;
}
