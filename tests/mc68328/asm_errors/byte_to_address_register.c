// EXPECT_ERROR_LINE: 7
// EXPECT_ERROR: 'addq.b' can't target an address register
// rcc rejects this asm block: a byte operation can't target An.
int main() {
#ifdef __MC68328__
    asm {
        addq.b #1,a5
    }
#endif
    return 0;
}
