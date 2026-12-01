// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: both use the program flag field
// rcc rejects this asm block: clf and stf share bits 14-17.
int main() {
#if defined(__PDP1__)
    asm {
        cla
        clf 1 stf 2
        hlt
    }
#endif
    return 0;
}
