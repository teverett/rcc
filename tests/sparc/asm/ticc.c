// Every Ticc condition with each software-trap-number form.
// Assembled through an asm block; the linked image must contain these big-endian
// instruction words in order (expected values from tests/isa/sparc.txt).
// EXPECT_WORDS: 0x91d02005 0x91d0207f 0x91d24000 0x91d2400a 0x91d06005 0x81d02005
// EXPECT_WORDS: 0x81d0207f 0x81d24000 0x81d2400a 0x81d06005 0x93d02005 0x93d0207f
// EXPECT_WORDS: 0x93d24000 0x93d2400a 0x93d06005 0x93d02005 0x93d0207f 0x93d24000
// EXPECT_WORDS: 0x93d2400a 0x93d06005 0x83d02005 0x83d0207f 0x83d24000 0x83d2400a
// EXPECT_WORDS: 0x83d06005 0x83d02005 0x83d0207f 0x83d24000 0x83d2400a 0x83d06005
// EXPECT_WORDS: 0x95d02005 0x95d0207f 0x95d24000 0x95d2400a 0x95d06005 0x85d02005
// EXPECT_WORDS: 0x85d0207f 0x85d24000 0x85d2400a 0x85d06005 0x97d02005 0x97d0207f
// EXPECT_WORDS: 0x97d24000 0x97d2400a 0x97d06005 0x87d02005 0x87d0207f 0x87d24000
// EXPECT_WORDS: 0x87d2400a 0x87d06005 0x99d02005 0x99d0207f 0x99d24000 0x99d2400a
// EXPECT_WORDS: 0x99d06005 0x89d02005 0x89d0207f 0x89d24000 0x89d2400a 0x89d06005
// EXPECT_WORDS: 0x9bd02005 0x9bd0207f 0x9bd24000 0x9bd2400a 0x9bd06005 0x9bd02005
// EXPECT_WORDS: 0x9bd0207f 0x9bd24000 0x9bd2400a 0x9bd06005 0x8bd02005 0x8bd0207f
// EXPECT_WORDS: 0x8bd24000 0x8bd2400a 0x8bd06005 0x8bd02005 0x8bd0207f 0x8bd24000
// EXPECT_WORDS: 0x8bd2400a 0x8bd06005 0x9dd02005 0x9dd0207f 0x9dd24000 0x9dd2400a
// EXPECT_WORDS: 0x9dd06005 0x8dd02005 0x8dd0207f 0x8dd24000 0x8dd2400a 0x8dd06005
// EXPECT_WORDS: 0x9fd02005 0x9fd0207f 0x9fd24000 0x9fd2400a 0x9fd06005 0x8fd02005
// EXPECT_WORDS: 0x8fd0207f 0x8fd24000 0x8fd2400a 0x8fd06005
int main() {
#if defined(__SPARC__)
    asm {
        ta 5
        ta 127
        ta %o1
        ta %o1+%o2
        ta %g1+5
        tn 5
        tn 127
        tn %o1
        tn %o1+%o2
        tn %g1+5
        tne 5
        tne 127
        tne %o1
        tne %o1+%o2
        tne %g1+5
        tnz 5
        tnz 127
        tnz %o1
        tnz %o1+%o2
        tnz %g1+5
        te 5
        te 127
        te %o1
        te %o1+%o2
        te %g1+5
        tz 5
        tz 127
        tz %o1
        tz %o1+%o2
        tz %g1+5
        tg 5
        tg 127
        tg %o1
        tg %o1+%o2
        tg %g1+5
        tle 5
        tle 127
        tle %o1
        tle %o1+%o2
        tle %g1+5
        tge 5
        tge 127
        tge %o1
        tge %o1+%o2
        tge %g1+5
        tl 5
        tl 127
        tl %o1
        tl %o1+%o2
        tl %g1+5
        tgu 5
        tgu 127
        tgu %o1
        tgu %o1+%o2
        tgu %g1+5
        tleu 5
        tleu 127
        tleu %o1
        tleu %o1+%o2
        tleu %g1+5
        tcc 5
        tcc 127
        tcc %o1
        tcc %o1+%o2
        tcc %g1+5
        tgeu 5
        tgeu 127
        tgeu %o1
        tgeu %o1+%o2
        tgeu %g1+5
        tcs 5
        tcs 127
        tcs %o1
        tcs %o1+%o2
        tcs %g1+5
        tlu 5
        tlu 127
        tlu %o1
        tlu %o1+%o2
        tlu %g1+5
        tpos 5
        tpos 127
        tpos %o1
        tpos %o1+%o2
        tpos %g1+5
        tneg 5
        tneg 127
        tneg %o1
        tneg %o1+%o2
        tneg %g1+5
        tvc 5
        tvc 127
        tvc %o1
        tvc %o1+%o2
        tvc %g1+5
        tvs 5
        tvs 127
        tvs %o1
        tvs %o1+%o2
        tvs %g1+5
    }
#endif
    return 0;
}
