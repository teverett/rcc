// AArch64 ldtr/sttr family.
// Assembled through an asm block; the linked image must contain these instruction
// words in order (expected values from tests/isa/arm64.txt).
// EXPECT_WORDS: 0xF8400841 0xF8500841 0xF84FF841 0xF8408841 0xB8400841 0xB8500841
// EXPECT_WORDS: 0xB84FF841 0xB8408841 0xF8000841 0xF8100841 0xF80FF841 0xF8008841
// EXPECT_WORDS: 0xB8000841 0xB8100841 0xB80FF841 0xB8008841 0x38400841 0x38500841
// EXPECT_WORDS: 0x384FF841 0x38408841 0x38000841 0x38100841 0x380FF841 0x38008841
// EXPECT_WORDS: 0x78400841 0x78500841 0x784FF841 0x78408841 0x78000841 0x78100841
// EXPECT_WORDS: 0x780FF841 0x78008841 0x38800841 0x38900841 0x388FF841 0x38808841
// EXPECT_WORDS: 0x38C00841 0x38D00841 0x38CFF841 0x38C08841 0x78800841 0x78900841
// EXPECT_WORDS: 0x788FF841 0x78808841 0x78C00841 0x78D00841 0x78CFF841 0x78C08841
// EXPECT_WORDS: 0xB8800841 0xB8900841 0xB88FF841 0xB8808841
int main() {
#if defined(__aarch64__)
    asm {
        ldtr x1, [x2]
        ldtr x1, [x2-256]
        ldtr x1, [x2+255]
        ldtr x1, [x2+8]
        ldtr w1, [x2]
        ldtr w1, [x2-256]
        ldtr w1, [x2+255]
        ldtr w1, [x2+8]
        sttr x1, [x2]
        sttr x1, [x2-256]
        sttr x1, [x2+255]
        sttr x1, [x2+8]
        sttr w1, [x2]
        sttr w1, [x2-256]
        sttr w1, [x2+255]
        sttr w1, [x2+8]
        ldtrb w1, [x2]
        ldtrb w1, [x2-256]
        ldtrb w1, [x2+255]
        ldtrb w1, [x2+8]
        sttrb w1, [x2]
        sttrb w1, [x2-256]
        sttrb w1, [x2+255]
        sttrb w1, [x2+8]
        ldtrh w1, [x2]
        ldtrh w1, [x2-256]
        ldtrh w1, [x2+255]
        ldtrh w1, [x2+8]
        sttrh w1, [x2]
        sttrh w1, [x2-256]
        sttrh w1, [x2+255]
        sttrh w1, [x2+8]
        ldtrsb x1, [x2]
        ldtrsb x1, [x2-256]
        ldtrsb x1, [x2+255]
        ldtrsb x1, [x2+8]
        ldtrsb w1, [x2]
        ldtrsb w1, [x2-256]
        ldtrsb w1, [x2+255]
        ldtrsb w1, [x2+8]
        ldtrsh x1, [x2]
        ldtrsh x1, [x2-256]
        ldtrsh x1, [x2+255]
        ldtrsh x1, [x2+8]
        ldtrsh w1, [x2]
        ldtrsh w1, [x2-256]
        ldtrsh w1, [x2+255]
        ldtrsh w1, [x2+8]
        ldtrsw x1, [x2]
        ldtrsw x1, [x2-256]
        ldtrsw x1, [x2+255]
        ldtrsw x1, [x2+8]
    }
#endif
    return 0;
}
