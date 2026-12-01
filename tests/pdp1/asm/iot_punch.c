// PDP-1 paper tape punch, run on open-simh's pdp1 with the punch attached: ppa punches IO bits
// 10-17 as one line (0123 -> 0x53), ppb punches IO bits 0-5 with hole 8 (0530000 -> 0x80|053),
// with and without the in-out wait.
// EXPECT_WORDS: 600006 000123 530000 220004 730005 220005 730006 220004 724005 730000
// EXPECT_WORDS: 220005 724006 730000
// EXPECT_PTP: 0x53 0xab 0x53 0xab
// EXPECT_REG: IO 530000
int r;
int main() {
#if defined(__PDP1__)
    asm {
        jmp pp_go
pp_a:   0123
pp_b:   0530000
pp_go:  lio pp_a
        ppa i
        lio pp_b
        ppb i
        lio pp_a
        ppa 04000
        iot i
        lio pp_b
        ppb 04000
        iot i
    }
#endif
    return r;
}
