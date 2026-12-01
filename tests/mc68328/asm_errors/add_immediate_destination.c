// EXPECT_ERROR_LINE: 7
// EXPECT_ERROR: can't use an immediate ('#3') as its destination
// rcc rejects this asm block: an immediate can't be written.
int main() {
#ifdef __MC68328__
    asm {
        add.l d0,#3
    }
#endif
    return 0;
}
