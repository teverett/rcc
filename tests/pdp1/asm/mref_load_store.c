// PDP-1 load/store memory-reference instructions (lac/dac/lio/dio/dap/dip/dzm), direct and
// indirect, run on open-simh's pdp1. dap/dip replace only the address (bits 6-17) or instruction
// (bits 0-5) part of the word; the final xor/ior fold every stored value into one result.
// EXPECT_WORDS: 600013 123456 000000 777777 000004 000005 000006 000000 220004 320005
// EXPECT_WORDS: 200006 260005 700000 300005 210010 250011 230007 330010 200006 270010
// EXPECT_WORDS: 761200 310010 350011 340004 200005 060006 040004
// EXPECT_REG: AC 777777
// EXPECT_REG: IO 123456
int r;
int main() {
#if defined(__PDP1__)
    asm {
        jmp ls_go
ls_a:   0123456
ls_b:   0
ls_c:   0777777
ls_pa:  ls_a
ls_pb:  ls_b
ls_pc:  ls_c
ls_t:   0
ls_go:  lio ls_a
        dio ls_b
        lac ls_c
        dap ls_b
        law 0
        dip ls_b
        lac i ls_pb
        dac i ls_pc
        lio i ls_pa
        dio i ls_pb
        lac ls_c
        dap i ls_pb
        cla cma
        dip i ls_pb
        dzm i ls_pc
        dzm ls_a
        lac ls_b
        xor ls_c
        ior ls_a
        dac G_r
    }
#endif
    return r;
}
