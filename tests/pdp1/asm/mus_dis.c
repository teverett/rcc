// PDP-1 programmed multiply/divide steps (mus/dis, the same opcodes as mul/div), direct and
// indirect, run on open-simh's pdp1 with its default CPU (Type 10 option not selected).
// mus: if IO bit 17 is set add C(Y) to AC; then rotate AC:IO right one place with AC bit 0 = 0.
// From AC=0, IO=1, Y=6: AC=3, IO=0; again: AC=1, IO=0400000.
// dis: rotate AC:IO left, IO bit 17 = complement of the old AC bit 0, then subtract C(Y) if that
// bit is one, else add C(Y)+1. From AC=0, IO=0, Y=5: AC=-5 (0777772), IO=1; again: AC=-5, IO=2.
// EXPECT_WORDS: 600013 000006 000005 000001 000004 000005 000000 400000 760200 220006
// EXPECT_WORDS: 540004 550007 520006 760400 320011 200011 520012 760400 760200 764000
// EXPECT_WORDS: 560005 570010
// EXPECT_REG: AC 777772
// EXPECT_REG: IO 000002
int r;
int main() {
#if defined(__PDP1__)
    asm {
        jmp ms_go
ms_y:   6
ms_d:   5
ms_one: 1
ms_py:  ms_y
ms_pd:  ms_d
ms_io:  0
ms_e:   0400000
ms_go:  cla
        lio ms_one
        mus ms_y
        mus i ms_py
        sas ms_one
        hlt
        dio ms_io
        lac ms_io
        sas ms_e
        hlt
        cla
        cli
        dis ms_d
        dis i ms_pd
        dac G_r
    }
#endif
    return r;
}
