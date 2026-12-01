// EXPECT_ERROR_LINE: 7
// EXPECT_ERROR: unknown instruction 'frob'
// rcc rejects this asm block: frob isn't a VAX instruction.
int main() {
#if defined(__VAX__)
    asm {
        frob r1,r2
    }
#endif
    return 0;
}
