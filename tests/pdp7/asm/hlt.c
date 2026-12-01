// PDP-7 hlt stops the processor (open-simh's pdp7 reports the halt and AC); xx is the same word.
// The `law 7` after it never runs.
// EXPECT_WORDS: 760005 740040 760007 740040
// EXPECT_REG: AC 760005
int main() {
#if defined(__PDP7__)
    asm {
        law 5
        hlt
        law 7
        xx
    }
#endif
    return 1;
}
