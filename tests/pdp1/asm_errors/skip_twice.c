// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'sza' appears twice
// rcc rejects this asm block: a skip member is named once.
int main() {
#if defined(__PDP1__)
    asm {
        cla
        sza sza
        hlt
    }
#endif
    return 0;
}
