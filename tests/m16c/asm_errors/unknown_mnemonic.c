// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: unknown instruction 'frob'
// rcc rejects this asm block: 'frob' is not an M16C instruction.
int main() {
#if defined(__M16C__)
    asm {
        nop
        frob r0
        nop
    }
#endif
    return 0;
}
