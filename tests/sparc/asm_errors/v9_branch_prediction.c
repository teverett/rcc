// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: branch prediction suffix ',pt' is SPARC V9
// rcc rejects this asm block: a SPARC V9 branch prediction suffix.
int x;
int main() {
#if defined(__SPARC__)
    asm {
        bne,pt sk_1
        nop
    sk_1:
    }
#endif
    return 0;
}
