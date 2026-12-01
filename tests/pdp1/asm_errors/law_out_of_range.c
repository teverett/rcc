// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: use 'law i N'
// rcc rejects this asm block: law N takes 0-07777.
int main() {
#if defined(__PDP1__)
    asm {
        cla
        law 010000
        hlt
    }
#endif
    return 0;
}
