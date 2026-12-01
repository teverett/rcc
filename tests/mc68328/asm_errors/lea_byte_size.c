// EXPECT_ERROR_LINE: 7
// EXPECT_ERROR: 'lea' can't take a .b size
// rcc rejects this asm block: LEA is always long.
int main() {
#ifdef __MC68328__
    asm {
        lea.b (a0),a1
    }
#endif
    return 0;
}
