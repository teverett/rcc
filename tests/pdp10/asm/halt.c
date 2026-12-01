// PDP-10 HALT (JRST 4,) from an asm block: the program stops with the accumulators as the block
// left them, so AC1 is 042 rather than main's return value.
// EXPECT_WORDS: 201040000042 254200000000
// EXPECT_AC: AC1 000000000042
// EXPECT_AC: AC2 000000000007
int main() {
#if defined(__PDP10__)
    asm {
        movei 2,7
        movei 1,042
        halt
    }
#endif
    return 0;
}
