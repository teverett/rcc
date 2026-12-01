// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: unknown instruction 'movl'
// rcc rejects this asm block: MOVL is an M32C instruction, not M16C/60.
int main() {
#if defined(__M16C__)
    asm {
        nop
        movl r2r0,r3r1
        nop
    }
#endif
    return 0;
}
