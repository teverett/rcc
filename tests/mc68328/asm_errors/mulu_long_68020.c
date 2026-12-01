// EXPECT_ERROR_LINE: 7
// EXPECT_ERROR: 'mulu.l' is a 68020 instruction
// rcc rejects this asm block: 32-bit MULU is a 68020 addition.
int main() {
#ifdef __MC68328__
    asm {
        mulu.l d0,d1
    }
#endif
    return 0;
}
