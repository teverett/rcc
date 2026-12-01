// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'sar' shift count 0 is out of range
// rcc rejects this asm block: a shift of 0 steps doesn't exist.
int main() {
#if defined(__PDP1__)
    asm {
        cla
        sar 0
        hlt
    }
#endif
    return 0;
}
