// Every FPop1/FPop2 instruction (conversions, moves, square roots, arithmetic, compares).
// Assembled through an asm block; the linked image must contain these big-endian
// instruction words in order (expected values from tests/isa/sparc.txt).
// EXPECT_WORDS: 0x85a01881 0x81a0189f 0x85a01901 0xbda0191f 0x89a01981 0xb9a0199f
// EXPECT_WORDS: 0x85a01a21 0x81a01a3f 0x83a01a42 0xbfa01a5e 0x83a01a64 0xbfa01a7c
// EXPECT_WORDS: 0x85a01921 0xbda0193f 0x89a019a1 0xb9a019bf 0x83a018c2 0xbfa018de
// EXPECT_WORDS: 0x89a019c2 0xb9a019de 0x83a018e4 0xbfa018fc 0x85a01964 0xbda0197c
// EXPECT_WORDS: 0x85a00021 0x81a0003f 0x85a000a1 0x81a000bf 0x85a00121 0x81a0013f
// EXPECT_WORDS: 0x85a00521 0x81a0053f 0x89a00542 0x81a0055e 0x91a00564 0x81a0057c
// EXPECT_WORDS: 0x87a04822 0xa3a7c820 0x89a00842 0xb5a7885c 0x91a00864 0xa9a70878
// EXPECT_WORDS: 0x87a048a2 0xa3a7c8a0 0x89a008c2 0xb5a788dc 0x91a008e4 0xa9a708f8
// EXPECT_WORDS: 0x87a04922 0xa3a7c920 0x89a00942 0xb5a7895c 0x91a00964 0xa9a70978
// EXPECT_WORDS: 0x87a049a2 0xa3a7c9a0 0x89a009c2 0xb5a789dc 0x91a009e4 0xa9a709f8
// EXPECT_WORDS: 0x89a04d22 0xb9a7cd3e 0x91a08dc4 0xb1a78ddc 0x81a84a22 0x81afca20
// EXPECT_WORDS: 0x81a88a44 0x81af8a40 0x81a90a68 0x81af0a60 0x81a84aa2 0x81afcaa0
// EXPECT_WORDS: 0x81a88ac4 0x81af8ac0 0x81a90ae8 0x81af0ae0
int main() {
#if defined(__SPARC__)
    asm {
        fitos %f1,%f2
        fitos %f31,%f0
        fitod %f1,%f2
        fitod %f31,%f30
        fitoq %f1,%f4
        fitoq %f31,%f28
        fstoi %f1,%f2
        fstoi %f31,%f0
        fdtoi %f2,%f1
        fdtoi %f30,%f31
        fqtoi %f4,%f1
        fqtoi %f28,%f31
        fstod %f1,%f2
        fstod %f31,%f30
        fstoq %f1,%f4
        fstoq %f31,%f28
        fdtos %f2,%f1
        fdtos %f30,%f31
        fdtoq %f2,%f4
        fdtoq %f30,%f28
        fqtos %f4,%f1
        fqtos %f28,%f31
        fqtod %f4,%f2
        fqtod %f28,%f30
        fmovs %f1,%f2
        fmovs %f31,%f0
        fnegs %f1,%f2
        fnegs %f31,%f0
        fabss %f1,%f2
        fabss %f31,%f0
        fsqrts %f1,%f2
        fsqrts %f31,%f0
        fsqrtd %f2,%f4
        fsqrtd %f30,%f0
        fsqrtq %f4,%f8
        fsqrtq %f28,%f0
        fadds %f1,%f2,%f3
        fadds %f31,%f0,%f17
        faddd %f0,%f2,%f4
        faddd %f30,%f28,%f26
        faddq %f0,%f4,%f8
        faddq %f28,%f24,%f20
        fsubs %f1,%f2,%f3
        fsubs %f31,%f0,%f17
        fsubd %f0,%f2,%f4
        fsubd %f30,%f28,%f26
        fsubq %f0,%f4,%f8
        fsubq %f28,%f24,%f20
        fmuls %f1,%f2,%f3
        fmuls %f31,%f0,%f17
        fmuld %f0,%f2,%f4
        fmuld %f30,%f28,%f26
        fmulq %f0,%f4,%f8
        fmulq %f28,%f24,%f20
        fdivs %f1,%f2,%f3
        fdivs %f31,%f0,%f17
        fdivd %f0,%f2,%f4
        fdivd %f30,%f28,%f26
        fdivq %f0,%f4,%f8
        fdivq %f28,%f24,%f20
        fsmuld %f1,%f2,%f4
        fsmuld %f31,%f30,%f28
        fdmulq %f2,%f4,%f8
        fdmulq %f30,%f28,%f24
        fcmps %f1,%f2
        fcmps %f31,%f0
        fcmpd %f2,%f4
        fcmpd %f30,%f0
        fcmpq %f4,%f8
        fcmpq %f28,%f0
        fcmpes %f1,%f2
        fcmpes %f31,%f0
        fcmped %f2,%f4
        fcmped %f30,%f0
        fcmpeq %f4,%f8
        fcmpeq %f28,%f0
    }
#endif
    return 0;
}
