// ARM hints (nop/yield/wfe/wfi/sev/dbg).
// Assembled through an asm block; the linked image must contain these instruction
// words in order (expected values from tests/isa/arm.txt).
// EXPECT_WORDS: 0xE320F000 0xE320F001 0xE320F002 0xE320F003 0xE320F004 0xE320F0F0
// EXPECT_WORDS: 0xE320F0FF
int main() {
#if defined(__ARMV7A__)
    asm {
        nop
        yield
        wfe
        wfi
        sev
        dbg 0
        dbg 15
    }
#endif
    return 0;
}
