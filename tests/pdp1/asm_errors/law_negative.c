// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: use 'law i N'
// rcc rejects this asm block: law -N is written law i N.
int main() {
#if defined(__PDP1__)
    asm {
        cla
        law -5
        hlt
    }
#endif
    return 0;
}
