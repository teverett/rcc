// PDP-1 cal (store AC in 0100, jump to 0101 with the return address in AC) and jda Y (store AC in
// Y, jump to Y+1 with the return address in AC), run on open-simh's pdp1. The cal handler is placed
// at 0100 with `. =`; result = 2*5 + 7.
// EXPECT_WORDS: 600004 700005 160000 700007 170107 200106
// EXPECT_REG: AC 000021
int r;
int main() {
#if defined(__PDP1__)
    asm {
        jmp cj_go
cj_s = .
. = 0100
cj_sv:  0
        dap cj_rt
        lac cj_sv
        add cj_sv
        dac cj_res
cj_rt:  jmp 0
cj_res: 0
cj_jd:  0
        dap cj_jr
        lac cj_jd
        add cj_res
        dac cj_res
cj_jr:  jmp 0
. = cj_s
cj_go:  law 5
        cal
        law 7
        jda cj_jd
        lac cj_res
        dac G_r
    }
#endif
    return r;
}
