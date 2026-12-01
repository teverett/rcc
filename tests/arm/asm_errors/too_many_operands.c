// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: takes 'rd, rm'
// rcc rejects this asm block: clz takes two registers.
int main() {
#if defined(__ARMV7A__)
    asm {
        nop
        clz r0, r1, r2
        nop
    }
#endif
    return 0;
}
