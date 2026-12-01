// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: offset 4096 is out of range -255..4095
// rcc rejects this asm block: LDR's immediate offset is 12 bits.
int main() {
#if defined(__STM32__)
    asm {
        nop
        ldr r0, [r1+4096]
        nop
    }
#endif
    return 0;
}
