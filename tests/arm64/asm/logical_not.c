// AArch64 bic/orn/eon/bics/mvn (shifted register).
// Assembled through an asm block; the linked image must contain these instruction
// words in order (expected values from tests/isa/arm64.txt).
// EXPECT_WORDS: 0x8A230041 0x0A230041 0x8A3D03FE 0x8A230441 0x8A23FC41 0x8A630841
// EXPECT_WORDS: 0x8AA30C41 0x8AE31041 0x8AE3FC41 0x0A237C41 0x0A637C41 0x0AA30441
// EXPECT_WORDS: 0x0AE37C41 0xAA230041 0x2A230041 0xAA3D03FE 0xAA230441 0xAA23FC41
// EXPECT_WORDS: 0xAA630841 0xAAA30C41 0xAAE31041 0xAAE3FC41 0x2A237C41 0x2A637C41
// EXPECT_WORDS: 0x2AA30441 0x2AE37C41 0xCA230041 0x4A230041 0xCA3D03FE 0xCA230441
// EXPECT_WORDS: 0xCA23FC41 0xCA630841 0xCAA30C41 0xCAE31041 0xCAE3FC41 0x4A237C41
// EXPECT_WORDS: 0x4A637C41 0x4AA30441 0x4AE37C41 0xEA230041 0x6A230041 0xEA3D03FE
// EXPECT_WORDS: 0xEA230441 0xEA23FC41 0xEA630841 0xEAA30C41 0xEAE31041 0xEAE3FC41
// EXPECT_WORDS: 0x6A237C41 0x6A637C41 0x6AA30441 0x6AE37C41 0xAA2203E1 0x2A2203E1
// EXPECT_WORDS: 0xAA220FE1 0x2AE27FE1 0xAA7EFFE0 0xAA3F03E1
int main() {
#if defined(__aarch64__)
    asm {
        bic x1, x2, x3
        bic w1, w2, w3
        bic x30, xzr, x29
        bic x1, x2, x3, lsl 1
        bic x1, x2, x3, lsl 63
        bic x1, x2, x3, lsr 2
        bic x1, x2, x3, asr 3
        bic x1, x2, x3, ror 4
        bic x1, x2, x3, ror 63
        bic w1, w2, w3, lsl 31
        bic w1, w2, w3, lsr 31
        bic w1, w2, w3, asr 1
        bic w1, w2, w3, ror 31
        orn x1, x2, x3
        orn w1, w2, w3
        orn x30, xzr, x29
        orn x1, x2, x3, lsl 1
        orn x1, x2, x3, lsl 63
        orn x1, x2, x3, lsr 2
        orn x1, x2, x3, asr 3
        orn x1, x2, x3, ror 4
        orn x1, x2, x3, ror 63
        orn w1, w2, w3, lsl 31
        orn w1, w2, w3, lsr 31
        orn w1, w2, w3, asr 1
        orn w1, w2, w3, ror 31
        eon x1, x2, x3
        eon w1, w2, w3
        eon x30, xzr, x29
        eon x1, x2, x3, lsl 1
        eon x1, x2, x3, lsl 63
        eon x1, x2, x3, lsr 2
        eon x1, x2, x3, asr 3
        eon x1, x2, x3, ror 4
        eon x1, x2, x3, ror 63
        eon w1, w2, w3, lsl 31
        eon w1, w2, w3, lsr 31
        eon w1, w2, w3, asr 1
        eon w1, w2, w3, ror 31
        bics x1, x2, x3
        bics w1, w2, w3
        bics x30, xzr, x29
        bics x1, x2, x3, lsl 1
        bics x1, x2, x3, lsl 63
        bics x1, x2, x3, lsr 2
        bics x1, x2, x3, asr 3
        bics x1, x2, x3, ror 4
        bics x1, x2, x3, ror 63
        bics w1, w2, w3, lsl 31
        bics w1, w2, w3, lsr 31
        bics w1, w2, w3, asr 1
        bics w1, w2, w3, ror 31
        mvn x1, x2
        mvn w1, w2
        mvn x1, x2, lsl 3
        mvn w1, w2, ror 31
        mvn x0, x30, lsr 63
        mvn x1, xzr
    }
#endif
    return 0;
}
