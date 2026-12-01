// MIPS II branch-likely instructions.
// Assembled through an asm block; the linked image must contain these big-endian
// instruction words in order (expected values from tests/isa/mips.txt).
// EXPECT_WORDS: 0x51090001 0x00000000 0x00000000 0x5109FFFE 0x00000000 0x55090001
// EXPECT_WORDS: 0x00000000 0x00000000 0x5509FFFE 0x00000000 0x59000001 0x00000000
// EXPECT_WORDS: 0x00000000 0x5BE0FFFE 0x00000000 0x5D000001 0x00000000 0x00000000
// EXPECT_WORDS: 0x5FE0FFFE 0x00000000 0x05020001 0x00000000 0x00000000 0x07E2FFFE
// EXPECT_WORDS: 0x00000000 0x05030001 0x00000000 0x00000000 0x07E3FFFE 0x00000000
// EXPECT_WORDS: 0x05120001 0x00000000 0x00000000 0x07F2FFFE 0x00000000 0x05130001
// EXPECT_WORDS: 0x00000000 0x00000000 0x07F3FFFE 0x00000000
int main() {
#if defined(__R10000__)
    asm {
        beql t0,t1,m174
        nop
m174:
m175:
        nop
        beql t0,t1,m175
        nop
        bnel t0,t1,m176
        nop
m176:
m177:
        nop
        bnel t0,t1,m177
        nop
        blezl t0,m178
        nop
m178:
m179:
        nop
        blezl ra,m179
        nop
        bgtzl t0,m180
        nop
m180:
m181:
        nop
        bgtzl ra,m181
        nop
        bltzl t0,m182
        nop
m182:
m183:
        nop
        bltzl ra,m183
        nop
        bgezl t0,m184
        nop
m184:
m185:
        nop
        bgezl ra,m185
        nop
        bltzall t0,m186
        nop
m186:
m187:
        nop
        bltzall ra,m187
        nop
        bgezall t0,m188
        nop
m188:
m189:
        nop
        bgezall ra,m189
        nop
    }
#endif
    return 0;
}
