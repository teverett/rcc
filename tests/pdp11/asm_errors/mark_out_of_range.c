// EXPECT_ERROR_LINE: 7
// EXPECT_ERROR: is outside 0..63
// rcc rejects this asm block: MARK's count is 6 bits.
int main() {
#if defined(__PDP11__)
    asm {
        mark 64
    }
#endif
    return 0;
}
