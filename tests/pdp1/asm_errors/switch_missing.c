// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'szs' needs a sense switch number 1-7
// rcc rejects this asm block: szs needs a switch number.
int main() {
#if defined(__PDP1__)
    asm {
        cla
        szs
        hlt
    }
#endif
    return 0;
}
