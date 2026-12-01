// EXPECT_ERROR_LINE: 7
// EXPECT_ERROR: unknown instruction 'mov'
// rcc rejects this asm block: an unknown mnemonic.
int main() {
#ifdef __MC68328__
    asm {
        mov.l d0,d1
    }
#endif
    return 0;
}
