// rcc's codegen dialect: bare register names, ldind/stind, and the align/db/dh/dw pseudo-ops.
// Assembled through an asm block; the linked image must contain these big-endian
// instruction words in order (expected values from tests/isa/sparc.txt).
// EXPECT_WORDS: 0x90100009 0x9402fff8 0x9c23a004 0x9e140013 0xd002a000 0xd202fff4
// EXPECT_WORDS: 0xd00aa000 0xd20afff4 0xd04aa000 0xd24afff4 0xd012a000 0xd212fff4
// EXPECT_WORDS: 0xd052a000 0xd252fff4 0xd023a000 0xc022efff 0xd02ba000 0xc02aefff
// EXPECT_WORDS: 0xd033a000 0xc032efff 0x01000000 0x01000000 0x12345678 0xffffffff
// EXPECT_WORDS: 0x1234ffff 0x010203ff
int main() {
#if defined(__SPARC__)
    asm {
        or g0,t1,t0
        add fp,-8,t2
        sub sp,4,sp
        or t3,t6,lr
        ldind t2,t0
        ldind fp,t1,-12
        ldindb t2,t0
        ldindb fp,t1,-12
        ldindsb t2,t0
        ldindsb fp,t1,-12
        ldindh t2,t0
        ldindh fp,t1,-12
        ldindsh t2,t0
        ldindsh fp,t1,-12
        stind sp,t0
        stind fp,g0,4095
        stindb sp,t0
        stindb fp,g0,4095
        stindh sp,t0
        stindh fp,g0,4095
        db 1
        align 4
        nop
        dw 0x12345678, -1
        dh 0x1234, 0xFFFF
        db 1, 2, 3, -1
    }
#endif
    return 0;
}
