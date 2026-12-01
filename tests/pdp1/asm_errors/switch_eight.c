// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'szs' sense switch 8 is out of range
// rcc rejects this asm block: switches are 1-6 (7 = all).
int main() {
#if defined(__PDP1__)
    asm {
        cla
        szs 8
        hlt
    }
#endif
    return 0;
}
