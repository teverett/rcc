// Cortex-M3 (ARMv7-M) 'hints' group: dbg, nop, sev, wfe, wfi, yield.
// Assembled through an asm block; the linked image must contain these halfwords in order
// (expected values from tests/isa/stm32.txt).
// EXPECT_HALFWORDS: 0xBF00 0xF3AF 0x8000 0xBF10 0xF3AF 0x8001 0xBF20 0xF3AF 0x8002 0xBF30
// EXPECT_HALFWORDS: 0xF3AF 0x8003 0xBF40 0xF3AF 0x8004 0xF3AF 0x80F0 0xF3AF 0x80FF
int main() {
#if defined(__STM32__)
    asm {
        nop
        nop.w
        yield
        yield.w
        wfe
        wfe.w
        wfi
        wfi.w
        sev
        sev.w
        dbg 0
        dbg 15
    }
#endif
    return 0;
}
