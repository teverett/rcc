// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: undefined symbol 'missing'
// rcc rejects this asm block: a branch to a label that doesn't exist.
int main() {
#ifdef __MC68328__
    asm {
        nop
        beq missing
    }
#endif
    return 0;
}
