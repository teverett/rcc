// EXPECT_ERROR_LINE: 7
// EXPECT_ERROR: 'muls' can't use an address register ('a1') as its source
// rcc rejects this asm block: MULS needs a data-mode source.
int main() {
#if defined(__68000__) && !defined(__MC68328__)
    asm {
        muls.w a1,d0
    }
#endif
    return 0;
}
