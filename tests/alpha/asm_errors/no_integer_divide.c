// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: unknown instruction 'divq'
// rcc rejects this asm block: integer divide, which the Alpha architecture does not have.
int main() {
#if defined(__alpha__)
    asm {
        nop
        divq t0,t1,t2
        nop
    }
#endif
    return 0;
}
