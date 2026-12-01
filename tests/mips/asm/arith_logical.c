// Three-register ALU instructions (add/addu/sub/subu/and/or/xor/nor/slt/sltu).
// Assembled through an asm block; the linked image must contain these big-endian
// instruction words in order (expected values from tests/isa/mips.txt).
// EXPECT_WORDS: 0x012A4020 0x0017F820 0x03F01820 0x012A4021 0x0017F821 0x03F01821
// EXPECT_WORDS: 0x012A4022 0x0017F822 0x03F01822 0x012A4023 0x0017F823 0x03F01823
// EXPECT_WORDS: 0x012A4024 0x0017F824 0x03F01824 0x012A4025 0x0017F825 0x03F01825
// EXPECT_WORDS: 0x012A4026 0x0017F826 0x03F01826 0x012A4027 0x0017F827 0x03F01827
// EXPECT_WORDS: 0x012A402A 0x0017F82A 0x03F0182A 0x012A402B 0x0017F82B 0x03F0182B
int main() {
#if defined(__R10000__)
    asm {
        add t0,t1,t2
        add ra,zero,s7
        add $3,$31,$16
        addu t0,t1,t2
        addu ra,zero,s7
        addu $3,$31,$16
        sub t0,t1,t2
        sub ra,zero,s7
        sub $3,$31,$16
        subu t0,t1,t2
        subu ra,zero,s7
        subu $3,$31,$16
        and t0,t1,t2
        and ra,zero,s7
        and $3,$31,$16
        or t0,t1,t2
        or ra,zero,s7
        or $3,$31,$16
        xor t0,t1,t2
        xor ra,zero,s7
        xor $3,$31,$16
        nor t0,t1,t2
        nor ra,zero,s7
        nor $3,$31,$16
        slt t0,t1,t2
        slt ra,zero,s7
        slt $3,$31,$16
        sltu t0,t1,t2
        sltu ra,zero,s7
        sltu $3,$31,$16
    }
#endif
    return 0;
}
