// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: a register can't be subtracted
// rcc rejects this asm block: a subtracted register in an address.
int x;
int main() {
#if defined(__SPARC__)
    asm {
        st %o0,[%o1-%o2]
    }
#endif
    return 0;
}
