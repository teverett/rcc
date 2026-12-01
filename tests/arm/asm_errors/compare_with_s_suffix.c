// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: invalid suffix 's' on 'cmp'
// rcc rejects this asm block: compares always set the flags and take no S suffix.
int main() {
#if defined(__ARMV7A__)
    asm {
        nop
        cmps r0, r1
        nop
    }
#endif
    return 0;
}
