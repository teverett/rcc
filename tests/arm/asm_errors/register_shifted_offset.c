// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: register-specified shift isn't allowed
// rcc rejects this asm block: a load offset can't be shifted by a register.
int main() {
#if defined(__ARMV7A__)
    asm {
        nop
        ldr r0, [r1+r2 lsl r3]
        nop
    }
#endif
    return 0;
}
