// Integer arithmetic/logical, tagged, multiply-step and V8 multiply/divide (format 3, op=2), register and signed 13-bit immediate forms.
// Assembled through an asm block; the linked image must contain these big-endian
// instruction words in order (expected values from tests/isa/sparc.txt).
// EXPECT_WORDS: 0x9002400a 0x8207c000 0xae007fff 0xbe062fff 0x9a04f000 0x9082400a
// EXPECT_WORDS: 0x8287c000 0xae807fff 0xbe862fff 0x9a84f000 0x9042400a 0x8247c000
// EXPECT_WORDS: 0xae407fff 0xbe462fff 0x9a44f000 0x90c2400a 0x82c7c000 0xaec07fff
// EXPECT_WORDS: 0xbec62fff 0x9ac4f000 0x9022400a 0x8227c000 0xae207fff 0xbe262fff
// EXPECT_WORDS: 0x9a24f000 0x90a2400a 0x82a7c000 0xaea07fff 0xbea62fff 0x9aa4f000
// EXPECT_WORDS: 0x9062400a 0x8267c000 0xae607fff 0xbe662fff 0x9a64f000 0x90e2400a
// EXPECT_WORDS: 0x82e7c000 0xaee07fff 0xbee62fff 0x9ae4f000 0x900a400a 0x820fc000
// EXPECT_WORDS: 0xae087fff 0xbe0e2fff 0x9a0cf000 0x908a400a 0x828fc000 0xae887fff
// EXPECT_WORDS: 0xbe8e2fff 0x9a8cf000 0x902a400a 0x822fc000 0xae287fff 0xbe2e2fff
// EXPECT_WORDS: 0x9a2cf000 0x90aa400a 0x82afc000 0xaea87fff 0xbeae2fff 0x9aacf000
// EXPECT_WORDS: 0x9012400a 0x8217c000 0xae107fff 0xbe162fff 0x9a14f000 0x9092400a
// EXPECT_WORDS: 0x8297c000 0xae907fff 0xbe962fff 0x9a94f000 0x9032400a 0x8237c000
// EXPECT_WORDS: 0xae307fff 0xbe362fff 0x9a34f000 0x90b2400a 0x82b7c000 0xaeb07fff
// EXPECT_WORDS: 0xbeb62fff 0x9ab4f000 0x901a400a 0x821fc000 0xae187fff 0xbe1e2fff
// EXPECT_WORDS: 0x9a1cf000 0x909a400a 0x829fc000 0xae987fff 0xbe9e2fff 0x9a9cf000
// EXPECT_WORDS: 0x903a400a 0x823fc000 0xae387fff 0xbe3e2fff 0x9a3cf000 0x90ba400a
// EXPECT_WORDS: 0x82bfc000 0xaeb87fff 0xbebe2fff 0x9abcf000 0x9052400a 0x8257c000
// EXPECT_WORDS: 0xae507fff 0xbe562fff 0x9a54f000 0x90d2400a 0x82d7c000 0xaed07fff
// EXPECT_WORDS: 0xbed62fff 0x9ad4f000 0x905a400a 0x825fc000 0xae587fff 0xbe5e2fff
// EXPECT_WORDS: 0x9a5cf000 0x90da400a 0x82dfc000 0xaed87fff 0xbede2fff 0x9adcf000
// EXPECT_WORDS: 0x9072400a 0x8277c000 0xae707fff 0xbe762fff 0x9a74f000 0x90f2400a
// EXPECT_WORDS: 0x82f7c000 0xaef07fff 0xbef62fff 0x9af4f000 0x907a400a 0x827fc000
// EXPECT_WORDS: 0xae787fff 0xbe7e2fff 0x9a7cf000 0x90fa400a 0x82ffc000 0xaef87fff
// EXPECT_WORDS: 0xbefe2fff 0x9afcf000 0x9102400a 0x8307c000 0xaf007fff 0xbf062fff
// EXPECT_WORDS: 0x9b04f000 0x9112400a 0x8317c000 0xaf107fff 0xbf162fff 0x9b14f000
// EXPECT_WORDS: 0x910a400a 0x830fc000 0xaf087fff 0xbf0e2fff 0x9b0cf000 0x911a400a
// EXPECT_WORDS: 0x831fc000 0xaf187fff 0xbf1e2fff 0x9b1cf000 0x9122400a 0x8327c000
// EXPECT_WORDS: 0xaf207fff 0xbf262fff 0x9b24f000
int main() {
#if defined(__SPARC__)
    asm {
        add %o1,%o2,%o0
        add %r31,%g0,%r1
        add %g1,-1,%l7
        add %i0,4095,%i7
        add %l3,-4096,%o5
        addcc %o1,%o2,%o0
        addcc %r31,%g0,%r1
        addcc %g1,-1,%l7
        addcc %i0,4095,%i7
        addcc %l3,-4096,%o5
        addx %o1,%o2,%o0
        addx %r31,%g0,%r1
        addx %g1,-1,%l7
        addx %i0,4095,%i7
        addx %l3,-4096,%o5
        addxcc %o1,%o2,%o0
        addxcc %r31,%g0,%r1
        addxcc %g1,-1,%l7
        addxcc %i0,4095,%i7
        addxcc %l3,-4096,%o5
        sub %o1,%o2,%o0
        sub %r31,%g0,%r1
        sub %g1,-1,%l7
        sub %i0,4095,%i7
        sub %l3,-4096,%o5
        subcc %o1,%o2,%o0
        subcc %r31,%g0,%r1
        subcc %g1,-1,%l7
        subcc %i0,4095,%i7
        subcc %l3,-4096,%o5
        subx %o1,%o2,%o0
        subx %r31,%g0,%r1
        subx %g1,-1,%l7
        subx %i0,4095,%i7
        subx %l3,-4096,%o5
        subxcc %o1,%o2,%o0
        subxcc %r31,%g0,%r1
        subxcc %g1,-1,%l7
        subxcc %i0,4095,%i7
        subxcc %l3,-4096,%o5
        and %o1,%o2,%o0
        and %r31,%g0,%r1
        and %g1,-1,%l7
        and %i0,4095,%i7
        and %l3,-4096,%o5
        andcc %o1,%o2,%o0
        andcc %r31,%g0,%r1
        andcc %g1,-1,%l7
        andcc %i0,4095,%i7
        andcc %l3,-4096,%o5
        andn %o1,%o2,%o0
        andn %r31,%g0,%r1
        andn %g1,-1,%l7
        andn %i0,4095,%i7
        andn %l3,-4096,%o5
        andncc %o1,%o2,%o0
        andncc %r31,%g0,%r1
        andncc %g1,-1,%l7
        andncc %i0,4095,%i7
        andncc %l3,-4096,%o5
        or %o1,%o2,%o0
        or %r31,%g0,%r1
        or %g1,-1,%l7
        or %i0,4095,%i7
        or %l3,-4096,%o5
        orcc %o1,%o2,%o0
        orcc %r31,%g0,%r1
        orcc %g1,-1,%l7
        orcc %i0,4095,%i7
        orcc %l3,-4096,%o5
        orn %o1,%o2,%o0
        orn %r31,%g0,%r1
        orn %g1,-1,%l7
        orn %i0,4095,%i7
        orn %l3,-4096,%o5
        orncc %o1,%o2,%o0
        orncc %r31,%g0,%r1
        orncc %g1,-1,%l7
        orncc %i0,4095,%i7
        orncc %l3,-4096,%o5
        xor %o1,%o2,%o0
        xor %r31,%g0,%r1
        xor %g1,-1,%l7
        xor %i0,4095,%i7
        xor %l3,-4096,%o5
        xorcc %o1,%o2,%o0
        xorcc %r31,%g0,%r1
        xorcc %g1,-1,%l7
        xorcc %i0,4095,%i7
        xorcc %l3,-4096,%o5
        xnor %o1,%o2,%o0
        xnor %r31,%g0,%r1
        xnor %g1,-1,%l7
        xnor %i0,4095,%i7
        xnor %l3,-4096,%o5
        xnorcc %o1,%o2,%o0
        xnorcc %r31,%g0,%r1
        xnorcc %g1,-1,%l7
        xnorcc %i0,4095,%i7
        xnorcc %l3,-4096,%o5
        umul %o1,%o2,%o0
        umul %r31,%g0,%r1
        umul %g1,-1,%l7
        umul %i0,4095,%i7
        umul %l3,-4096,%o5
        umulcc %o1,%o2,%o0
        umulcc %r31,%g0,%r1
        umulcc %g1,-1,%l7
        umulcc %i0,4095,%i7
        umulcc %l3,-4096,%o5
        smul %o1,%o2,%o0
        smul %r31,%g0,%r1
        smul %g1,-1,%l7
        smul %i0,4095,%i7
        smul %l3,-4096,%o5
        smulcc %o1,%o2,%o0
        smulcc %r31,%g0,%r1
        smulcc %g1,-1,%l7
        smulcc %i0,4095,%i7
        smulcc %l3,-4096,%o5
        udiv %o1,%o2,%o0
        udiv %r31,%g0,%r1
        udiv %g1,-1,%l7
        udiv %i0,4095,%i7
        udiv %l3,-4096,%o5
        udivcc %o1,%o2,%o0
        udivcc %r31,%g0,%r1
        udivcc %g1,-1,%l7
        udivcc %i0,4095,%i7
        udivcc %l3,-4096,%o5
        sdiv %o1,%o2,%o0
        sdiv %r31,%g0,%r1
        sdiv %g1,-1,%l7
        sdiv %i0,4095,%i7
        sdiv %l3,-4096,%o5
        sdivcc %o1,%o2,%o0
        sdivcc %r31,%g0,%r1
        sdivcc %g1,-1,%l7
        sdivcc %i0,4095,%i7
        sdivcc %l3,-4096,%o5
        taddcc %o1,%o2,%o0
        taddcc %r31,%g0,%r1
        taddcc %g1,-1,%l7
        taddcc %i0,4095,%i7
        taddcc %l3,-4096,%o5
        taddcctv %o1,%o2,%o0
        taddcctv %r31,%g0,%r1
        taddcctv %g1,-1,%l7
        taddcctv %i0,4095,%i7
        taddcctv %l3,-4096,%o5
        tsubcc %o1,%o2,%o0
        tsubcc %r31,%g0,%r1
        tsubcc %g1,-1,%l7
        tsubcc %i0,4095,%i7
        tsubcc %l3,-4096,%o5
        tsubcctv %o1,%o2,%o0
        tsubcctv %r31,%g0,%r1
        tsubcctv %g1,-1,%l7
        tsubcctv %i0,4095,%i7
        tsubcctv %l3,-4096,%o5
        mulscc %o1,%o2,%o0
        mulscc %r31,%g0,%r1
        mulscc %g1,-1,%l7
        mulscc %i0,4095,%i7
        mulscc %l3,-4096,%o5
    }
#endif
    return 0;
}
