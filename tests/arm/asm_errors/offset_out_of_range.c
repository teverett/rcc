// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: out of range -4095..4095
// rcc rejects this asm block: a word load's immediate offset is 12 bits.
int main() {
#if defined(__ARMV7A__)
    asm {
        nop
        ldr r0, [r1+4096]
        nop
    }
#endif
    return 0;
}
