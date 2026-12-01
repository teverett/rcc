// Alpha opcode 0x11 logical, conditional move, amask/implver.
// Assembled through an asm block; the linked image must contain these instruction
// words in order (expected values from tests/isa/alpha.txt).
// EXPECT_WORDS: 0x44220003 0x443FF003 0x44220103 0x443FF103 0x44220283 0x443FF283
// EXPECT_WORDS: 0x442202C3 0x443FF2C3 0x44220403 0x443FF403 0x44220483 0x443FF483
// EXPECT_WORDS: 0x442204C3 0x443FF4C3 0x44220503 0x443FF503 0x44220803 0x443FF803
// EXPECT_WORDS: 0x44220883 0x443FF883 0x442208C3 0x443FF8C3 0x44220903 0x443FF903
// EXPECT_WORDS: 0x44220C83 0x443FFC83 0x44220CC3 0x443FFCC3 0x47E20C23 0x47E0FC23
// EXPECT_WORDS: 0x47E03D83
int main() {
#if defined(__alpha__)
    asm {
        and t0,t1,t2
        and t0,255,t2
        bic t0,t1,t2
        bic t0,255,t2
        cmovlbs t0,t1,t2
        cmovlbs t0,255,t2
        cmovlbc t0,t1,t2
        cmovlbc t0,255,t2
        bis t0,t1,t2
        bis t0,255,t2
        cmoveq t0,t1,t2
        cmoveq t0,255,t2
        cmovne t0,t1,t2
        cmovne t0,255,t2
        ornot t0,t1,t2
        ornot t0,255,t2
        xor t0,t1,t2
        xor t0,255,t2
        cmovlt t0,t1,t2
        cmovlt t0,255,t2
        cmovge t0,t1,t2
        cmovge t0,255,t2
        eqv t0,t1,t2
        eqv t0,255,t2
        cmovle t0,t1,t2
        cmovle t0,255,t2
        cmovgt t0,t1,t2
        cmovgt t0,255,t2
        amask t1,t2
        amask 7,t2
        implver t2
    }
#endif
    return 0;
}
