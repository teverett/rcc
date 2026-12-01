// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'rcl' shift count 10 is out of range
// rcc rejects this asm block: bits 9-17 hold at most 9 steps.
int main() {
#if defined(__PDP1__)
    asm {
        cla
        rcl 10
        hlt
    }
#endif
    return 0;
}
