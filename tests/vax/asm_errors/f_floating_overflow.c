// EXPECT_ERROR_LINE: 7
// EXPECT_ERROR: outside F_floating's range
// rcc rejects this asm block: 1e39 is beyond F_floating's 1.7e38.
int main() {
#if defined(__VAX__)
    asm {
        movf #1e39,r0
    }
#endif
    return 0;
}
