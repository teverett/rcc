// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: unknown instruction 'ld'
// rcc rejects this asm block: M16C has no LD; loads are MOV.
int main() {
#if defined(__M16C__)
    asm {
        nop
        ld a0,r0
        nop
    }
#endif
    return 0;
}
