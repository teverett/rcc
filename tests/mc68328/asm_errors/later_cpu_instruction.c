// EXPECT_ERROR_LINE: 7
// EXPECT_ERROR: 'bkpt' is a 68010 instruction, not part of the 68000
// rcc rejects this asm block: BKPT isn't on the MC68328's 68EC000 core.
int main() {
#ifdef __MC68328__
    asm {
        bkpt #3
    }
#endif
    return 0;
}
