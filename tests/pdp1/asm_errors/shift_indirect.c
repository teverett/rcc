// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: has no indirect form
// rcc rejects this asm block: bit 5 of a shift selects its direction.
int main() {
#if defined(__PDP1__)
    asm {
        cla
        ral i 1
        hlt
    }
#endif
    return 0;
}
