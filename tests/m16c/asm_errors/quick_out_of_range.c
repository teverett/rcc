// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'add.w:q' immediate 9 is out of range (-8..7)
// rcc rejects this asm block: #IMM4 is -8..7.
int main() {
#if defined(__M16C__)
    asm {
        nop
        add.w:q 9,r0
        nop
    }
#endif
    return 0;
}
