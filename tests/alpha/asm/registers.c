// Alpha every integer and floating-point register name.
// Assembled through an asm block; the linked image must contain these instruction
// words in order (expected values from tests/isa/alpha.txt).
// EXPECT_WORDS: 0x44000400 0x44210401 0x44420402 0x44630403 0x44840404 0x44A50405
// EXPECT_WORDS: 0x44C60406 0x44E70407 0x45080408 0x45290409 0x454A040A 0x456B040B
// EXPECT_WORDS: 0x458C040C 0x45AD040D 0x45CE040E 0x45EF040F 0x46100410 0x46310411
// EXPECT_WORDS: 0x46520412 0x46730413 0x46940414 0x46B50415 0x46D60416 0x46F70417
// EXPECT_WORDS: 0x47180418 0x47390419 0x475A041A 0x477B041B 0x479C041C 0x47BD041D
// EXPECT_WORDS: 0x47DE041E 0x47FF041F 0x44220403 0x476F041F 0x5C3E041F
int main() {
#if defined(__alpha__)
    asm {
        bis v0,v0,v0
        bis t0,t0,t0
        bis t1,t1,t1
        bis t2,t2,t2
        bis t3,t3,t3
        bis t4,t4,t4
        bis t5,t5,t5
        bis t6,t6,t6
        bis t7,t7,t7
        bis s0,s0,s0
        bis s1,s1,s1
        bis s2,s2,s2
        bis s3,s3,s3
        bis s4,s4,s4
        bis s5,s5,s5
        bis fp,fp,fp
        bis a0,a0,a0
        bis a1,a1,a1
        bis a2,a2,a2
        bis a3,a3,a3
        bis a4,a4,a4
        bis a5,a5,a5
        bis t8,t8,t8
        bis t9,t9,t9
        bis t10,t10,t10
        bis t11,t11,t11
        bis ra,ra,ra
        bis t12,t12,t12
        bis at,at,at
        bis gp,gp,gp
        bis sp,sp,sp
        bis zero,zero,zero
        bis $1,$2,$3
        bis pv,s6,$31
        cpys $f1,$f30,f31
    }
#endif
    return 0;
}
