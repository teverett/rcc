// EXPECT_ERROR_LINE: 7
// EXPECT_ERROR: must be 1 to 16 bytes
// rcc rejects this asm block: MOVM moves at most 16 bytes.
int main() {
#if defined(__NS32K__)
    asm {
        movmb 0(r0), 0(r1), 17
    }
#endif
    return 0;
}
