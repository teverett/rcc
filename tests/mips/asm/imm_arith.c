// Sign-extended immediate ALU instructions (addi/addiu/slti/sltiu).
// Assembled through an asm block; the linked image must contain these big-endian
// instruction words in order (expected values from tests/isa/mips.txt).
// EXPECT_WORDS: 0x21280000 0x21287FFF 0x21288000 0x23BDFFF8 0x25280000 0x25287FFF
// EXPECT_WORDS: 0x25288000 0x27BDFFF8 0x29280000 0x29287FFF 0x29288000 0x2BBDFFF8
// EXPECT_WORDS: 0x2D280000 0x2D287FFF 0x2D288000 0x2FBDFFF8
int main() {
#if defined(__R10000__)
    asm {
        addi t0,t1,0
        addi t0,t1,32767
        addi t0,t1,-32768
        addi sp,sp,-8
        addiu t0,t1,0
        addiu t0,t1,32767
        addiu t0,t1,-32768
        addiu sp,sp,-8
        slti t0,t1,0
        slti t0,t1,32767
        slti t0,t1,-32768
        slti sp,sp,-8
        sltiu t0,t1,0
        sltiu t0,t1,32767
        sltiu t0,t1,-32768
        sltiu sp,sp,-8
    }
#endif
    return 0;
}
