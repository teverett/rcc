// EXPECT_ERROR_LINE: 9
// EXPECT_ERROR: 'sethi' takes %hi(symbol) for an address
// rcc rejects this asm block: SETHI of a bare label instead of %hi(label).
int x;
int main() {
#if defined(__SPARC__)
    asm {
    sk_1:
        sethi sk_1,%o0
    }
#endif
    return 0;
}
