// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: outside the 12-bit address field
// rcc rejects this asm block: a memory-reference address must fit 12 bits.
int main() {
#if defined(__PDP1__)
    asm {
        cla
        lac 010000
        hlt
    }
#endif
    return 0;
}
