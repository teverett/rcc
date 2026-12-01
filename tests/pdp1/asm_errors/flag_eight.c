// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'clf' program flag 8 is out of range
// rcc rejects this asm block: flags are 1-6 (7 = all).
int main() {
#if defined(__PDP1__)
    asm {
        cla
        clf 8
        hlt
    }
#endif
    return 0;
}
