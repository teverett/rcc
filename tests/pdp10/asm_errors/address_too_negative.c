// EXPECT_ERROR_LINE: 7
// EXPECT_ERROR: out of range
// rcc rejects this asm block: A negative Y must fit 18 bits as two's complement.
int main() {
#if defined(__PDP10__)
    asm {
        movei 1,-0400001
    }
#endif
    return 0;
}
