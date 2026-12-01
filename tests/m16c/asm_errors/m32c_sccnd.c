// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: unknown instruction 'scz'
// rcc rejects this asm block: SCcnd is an M32C instruction, not M16C/60.
int main() {
#if defined(__M16C__)
    asm {
        nop
        scz r0
        nop
    }
#endif
    return 0;
}
