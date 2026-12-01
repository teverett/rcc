// EXPECT_ERROR_LINE: 10
// EXPECT_ERROR: duplicate label 'Pdone'
// rcc rejects this asm block: a label defined twice.
int x;
int main() {
#if defined(__POWERPC__)
    asm {
    Pdone:
        nop
    Pdone:
    }
#endif
    return 0;
}
