// EXPECT_ERROR_LINE: 9
// EXPECT_ERROR: label 'dup_x' is defined twice
// rcc rejects this asm block: the same label defined twice.
int x;
int main() {
#if defined(__R10000__)
    asm {
dup_x:  nop
dup_x:  nop
    }
#endif
    return 0;
}
