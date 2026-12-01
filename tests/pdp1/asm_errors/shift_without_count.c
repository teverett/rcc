// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'ral' needs a shift count 1-9
// rcc rejects this asm block: shift instructions need a step count.
int main() {
#if defined(__PDP1__)
    asm {
        cla
        ral
        hlt
    }
#endif
    return 0;
}
