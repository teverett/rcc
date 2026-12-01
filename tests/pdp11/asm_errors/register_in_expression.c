// EXPECT_ERROR_LINE: 7
// EXPECT_ERROR: can't be used in an expression
// rcc rejects this asm block: A register isn't a value.
int main() {
#if defined(__PDP11__)
    asm {
        mov #r1+2,r0
    }
#endif
    return 0;
}
