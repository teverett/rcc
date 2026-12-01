// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: unknown instruction 'jhi'
// rcc rejects this asm block: HI isn't an M16C condition (GTU is).
int main() {
#if defined(__M16C__)
    asm {
        nop
        jhi nowhere
        nop
    }
#endif
    return 0;
}
