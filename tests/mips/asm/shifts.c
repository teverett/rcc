// Immediate and variable shifts (sll/srl/sra/sllv/srlv/srav).
// Assembled through an asm block; the linked image must contain these big-endian
// instruction words in order (expected values from tests/isa/mips.txt).
// EXPECT_WORDS: 0x00094000 0x00094040 0x001F8FC0 0x00094002 0x00094042 0x001F8FC2
// EXPECT_WORDS: 0x00094003 0x00094043 0x001F8FC3 0x01494004 0x00FF8004 0x01494006
// EXPECT_WORDS: 0x00FF8006 0x01494007 0x00FF8007
int main() {
#if defined(__R10000__)
    asm {
        sll t0,t1,0
        sll t0,t1,1
        sll s1,ra,31
        srl t0,t1,0
        srl t0,t1,1
        srl s1,ra,31
        sra t0,t1,0
        sra t0,t1,1
        sra s1,ra,31
        sllv t0,t1,t2
        sllv s0,ra,a3
        srlv t0,t1,t2
        srlv s0,ra,a3
        srav t0,t1,t2
        srav s0,ra,a3
    }
#endif
    return 0;
}
