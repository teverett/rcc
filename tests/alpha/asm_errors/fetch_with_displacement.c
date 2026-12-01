// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: takes no displacement
// rcc rejects this asm block: fetch, whose displacement field holds its function code.
int main() {
#if defined(__alpha__)
    asm {
        nop
        fetch 8(t1)
        nop
    }
#endif
    return 0;
}
