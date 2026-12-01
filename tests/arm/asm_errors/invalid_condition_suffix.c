// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: invalid suffix 'xx' on 'add'
// rcc rejects this asm block: a condition-code suffix ARM does not define.
int main() {
#if defined(__ARMV7A__)
    asm {
        nop
        addxx r0, r1, r2
        nop
    }
#endif
    return 0;
}
