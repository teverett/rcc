// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'wr' takes 3 operands, not 2
// rcc rejects this asm block: WR without its rs1 operand.
int x;
int main() {
#if defined(__SPARC__)
    asm {
        wr %o1,%y
    }
#endif
    return 0;
}
