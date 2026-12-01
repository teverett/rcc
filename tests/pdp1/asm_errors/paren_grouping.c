// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: '(...)' grouping isn't part of the pdp1 dialect
// rcc rejects this asm block: no parenthesised expressions.
int main() {
#if defined(__PDP1__)
    asm {
        cla
        lac (1+2)
        hlt
    }
#endif
    return 0;
}
