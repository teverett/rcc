// Cortex-M3 (ARMv7-M) 'memory_layout' group: db, dh, dw.
// Assembled through an asm block; the linked image must contain these halfwords in order
// (expected values from tests/isa/stm32.txt).
// EXPECT_HALFWORDS: 0x2000 0x2000 0x0001 0x0000 0xFFFF 0xFFFF 0x1234 0xABCD 0x0201 0x0403
int main() {
#if defined(__STM32__)
    asm {
        dw 0x20002000
        dw 1, 0xffffffff
        dh 0x1234, 0xabcd
        db 1, 2, 3, 4
    }
#endif
    return 0;
}
