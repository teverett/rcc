// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'szf' program flag 0 is out of range
// rcc rejects this asm block: flags are 1-6 (7 = all).
int main() {
#if defined(__PDP1__)
    asm {
        cla
        szf 0
        hlt
    }
#endif
    return 0;
}
