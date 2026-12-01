// MIPS I conditional branches and branch-and-link.
// Assembled through an asm block; the linked image must contain these big-endian
// instruction words in order (expected values from tests/isa/mips.txt).
// EXPECT_WORDS: 0x11090001 0x00000000 0x00000000 0x1109FFFE 0x00000000 0x1000FFFF
// EXPECT_WORDS: 0x00000000 0x15090001 0x00000000 0x00000000 0x1509FFFE 0x00000000
// EXPECT_WORDS: 0x1400FFFF 0x00000000 0x19000001 0x00000000 0x00000000 0x1BE0FFFE
// EXPECT_WORDS: 0x00000000 0x1D000001 0x00000000 0x00000000 0x1FE0FFFE 0x00000000
// EXPECT_WORDS: 0x05000001 0x00000000 0x00000000 0x07E0FFFE 0x00000000 0x05010001
// EXPECT_WORDS: 0x00000000 0x00000000 0x07E1FFFE 0x00000000 0x05100001 0x00000000
// EXPECT_WORDS: 0x00000000 0x07F0FFFE 0x00000000 0x05110001 0x00000000 0x00000000
// EXPECT_WORDS: 0x07F1FFFE 0x00000000
int main() {
#if defined(__R10000__)
    asm {
        beq t0,t1,m156
        nop
m156:
m157:
        nop
        beq t0,t1,m157
        nop
m158: beq zero,zero,m158
        nop
        bne t0,t1,m159
        nop
m159:
m160:
        nop
        bne t0,t1,m160
        nop
m161: bne zero,zero,m161
        nop
        blez t0,m162
        nop
m162:
m163:
        nop
        blez ra,m163
        nop
        bgtz t0,m164
        nop
m164:
m165:
        nop
        bgtz ra,m165
        nop
        bltz t0,m166
        nop
m166:
m167:
        nop
        bltz ra,m167
        nop
        bgez t0,m168
        nop
m168:
m169:
        nop
        bgez ra,m169
        nop
        bltzal t0,m170
        nop
m170:
m171:
        nop
        bltzal ra,m171
        nop
        bgezal t0,m172
        nop
m172:
m173:
        nop
        bgezal ra,m173
        nop
    }
#endif
    return 0;
}
