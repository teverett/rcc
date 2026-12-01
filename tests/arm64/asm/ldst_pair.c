// AArch64 ldp/stp/ldpsw/ldnp/stnp.
// Assembled through an asm block; the linked image must contain these instruction
// words in order (expected values from tests/isa/arm64.txt).
// EXPECT_WORDS: 0xA9400861 0xA9408861 0xA9600BE1 0xA95F8BE1 0xA9FF7BFD 0xA9DF8861
// EXPECT_WORDS: 0xA8C17BFD 0xA8E00861 0x29400861 0x29408861 0x29600BE1 0x295F8BE1
// EXPECT_WORDS: 0x29FF7BFD 0x29DF8861 0x28C17BFD 0x28E00861 0xA9417FE1 0xA9000861
// EXPECT_WORDS: 0xA9008861 0xA9200BE1 0xA91F8BE1 0xA9BF7BFD 0xA99F8861 0xA8817BFD
// EXPECT_WORDS: 0xA8A00861 0x29000861 0x29008861 0x29200BE1 0x291F8BE1 0x29BF7BFD
// EXPECT_WORDS: 0x299F8861 0x28817BFD 0x28A00861 0xA90107FF 0x69400861 0x69600BE1
// EXPECT_WORDS: 0x695F8861 0x69FF0861 0x68C10861 0xA8400861 0xA8600BE1 0xA85F8861
// EXPECT_WORDS: 0x28600861 0x285F8861 0xA8000861 0xA8200BE1 0xA81F8861 0x28200861
// EXPECT_WORDS: 0x281F8861
int main() {
#if defined(__aarch64__)
    asm {
        ldp x1, x2, [x3]
        ldp x1, x2, [x3+8]
        ldp x1, x2, [sp-512]
        ldp x1, x2, [sp+504]
        ldp x29, x30, wb [sp-16]
        ldp x1, x2, wb [x3+504]
        ldp x29, x30, [sp], 16
        ldp x1, x2, [x3], -512
        ldp w1, w2, [x3]
        ldp w1, w2, [x3+4]
        ldp w1, w2, [sp-256]
        ldp w1, w2, [sp+252]
        ldp w29, w30, wb [sp-8]
        ldp w1, w2, wb [x3+252]
        ldp w29, w30, [sp], 8
        ldp w1, w2, [x3], -256
        ldp x1, xzr, [sp+16]
        stp x1, x2, [x3]
        stp x1, x2, [x3+8]
        stp x1, x2, [sp-512]
        stp x1, x2, [sp+504]
        stp x29, x30, wb [sp-16]
        stp x1, x2, wb [x3+504]
        stp x29, x30, [sp], 16
        stp x1, x2, [x3], -512
        stp w1, w2, [x3]
        stp w1, w2, [x3+4]
        stp w1, w2, [sp-256]
        stp w1, w2, [sp+252]
        stp w29, w30, wb [sp-8]
        stp w1, w2, wb [x3+252]
        stp w29, w30, [sp], 8
        stp w1, w2, [x3], -256
        stp xzr, x1, [sp+16]
        ldpsw x1, x2, [x3]
        ldpsw x1, x2, [sp-256]
        ldpsw x1, x2, [x3+252]
        ldpsw x1, x2, wb [x3-8]
        ldpsw x1, x2, [x3], 8
        ldnp x1, x2, [x3]
        ldnp x1, x2, [sp-512]
        ldnp x1, x2, [x3+504]
        ldnp w1, w2, [x3-256]
        ldnp w1, w2, [x3+252]
        stnp x1, x2, [x3]
        stnp x1, x2, [sp-512]
        stnp x1, x2, [x3+504]
        stnp w1, w2, [x3-256]
        stnp w1, w2, [x3+252]
    }
#endif
    return 0;
}
