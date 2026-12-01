// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: outside the 12-bit address field
// rcc rejects this asm block: a negative address wraps outside the 12-bit field.
int main() {
#if defined(__PDP1__)
    asm {
        cla
        dac -1
        hlt
    }
#endif
    return 0;
}
