// Shifts (register and immediate count) and SAVE/RESTORE (register, immediate, trivial).
// Assembled through an asm block; the linked image must contain these big-endian
// instruction words in order (expected values from tests/isa/sparc.txt).
// EXPECT_WORDS: 0x912a400a 0x912a6000 0x8f2fe01f 0x9132400a 0x91326000 0x8f37e01f
// EXPECT_WORDS: 0x913a400a 0x913a6000 0x8f3fe01f 0x91e2400a 0x9de3bfa0 0x81e00000
// EXPECT_WORDS: 0x91ea400a 0x9debbfa0 0x81e80000
int main() {
#if defined(__SPARC__)
    asm {
        sll %o1,%o2,%o0
        sll %o1,0,%o0
        sll %i7,31,%g7
        srl %o1,%o2,%o0
        srl %o1,0,%o0
        srl %i7,31,%g7
        sra %o1,%o2,%o0
        sra %o1,0,%o0
        sra %i7,31,%g7
        save %o1,%o2,%o0
        save %sp,-96,%sp
        save
        restore %o1,%o2,%o0
        restore %sp,-96,%sp
        restore
    }
#endif
    return 0;
}
