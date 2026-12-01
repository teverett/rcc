// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: can't write back
// rcc rejects this asm block: stm (user registers) can't write back.
int main() {
#if defined(__ARMV7A__)
    asm {
        nop
        stm wb r0, r1, user
        nop
    }
#endif
    return 0;
}
