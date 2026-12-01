// Pseudo-instructions (nop/move/not/neg/negu/li/b/bal/beqz/bnez).
// Assembled through an asm block; the linked image must contain these big-endian
// instruction words in order (expected values from tests/isa/mips.txt).
// EXPECT_WORDS: 0x00000000 0x01204025 0x01204027 0x00094022 0x00094023 0x2408FFFB
// EXPECT_WORDS: 0x34088000 0x3C080001 0x3C081234 0x35085678 0x3C08FFFE 0x3508FFFF
// EXPECT_WORDS: 0x10000001 0x00000000 0x04110001 0x00000000 0x11000001 0x00000000
// EXPECT_WORDS: 0x15000001 0x00000000
int main() {
#if defined(__R10000__)
    asm {
        nop
        move t0,t1
        not t0,t1
        neg t0,t1
        negu t0,t1
        li t0,-5
        li t0,0x8000
        li t0,0x10000
        li t0,0x12345678
        li t0,-65537
        b m264
        nop
m264:
        bal m265
        nop
m265:
        beqz t0,m266
        nop
m266:
        bnez t0,m267
        nop
m267:
    }
#endif
    return 0;
}
