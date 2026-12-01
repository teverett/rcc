// PDP-7 teleprinter: tls prints AC bits 10-17, tsf skips once it is done, tcf clears the flag.
// Run on open-simh's pdp7, which prints "OK" on its console.
// EXPECT_WORDS: 760000 040300 760117 240300 700406 700401
// EXPECT_WORDS: 703302
// EXPECT_TTY: OK
// EXPECT_REG: AC 000113
int r;
int main() {
#if defined(__PDP7__)
    asm {
        law 0
        dac 0300
        law 0117
        xor 0300
        tls
        tsf
        jmp .-1
        law 0113
        xor 0300
        tls
        tsf
        jmp .-1
        tcf
        dac G_r
        caf
    }
#endif
    return r;
}
