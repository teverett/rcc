// PDP-7 tape punch, run on open-simh's pdp7: psa punches AC bits 10-17, pls clears the flag and
// punches, psb punches AC bits 12-17 as a binary frame (channel 8 punched), psf skips when the
// punch is done and pcf clears its flag.
// EXPECT_WORDS: 760000 040300 760101 240300 700204 700201
// EXPECT_WORDS: 760045 240300 700202 700244 700201
// EXPECT_PTP: 0x41 0x42 0xa5
int main() {
#if defined(__PDP7__)
    asm {
        law 0
        dac 0300
        law 0101
        xor 0300
        psa
        psf
        jmp .-1
        law 0102
        xor 0300
        pls
        psf
        jmp .-1
        law 045
        xor 0300
        pcf
        psb
        psf
        jmp .-1
    }
#endif
    return 0;
}
