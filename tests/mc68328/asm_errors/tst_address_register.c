// EXPECT_ERROR_LINE: 7
// EXPECT_ERROR: 'tst' can't use an address register ('a0') as its operand
// rcc rejects this asm block: the 68000's TST has no An form.
int main() {
#ifdef __MC68328__
    asm {
        tst.w a0
    }
#endif
    return 0;
}
