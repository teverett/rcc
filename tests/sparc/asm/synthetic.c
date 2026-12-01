// The manual's synthetic instructions (Table A-1).
// Assembled through an asm block; the linked image must contain these big-endian
// instruction words in order (expected values from tests/isa/sparc.txt).
// EXPECT_WORDS: 0x80a2400a 0x80a27ffb 0x80900009 0x943a4000 0x923a4000 0x9620000a
// EXPECT_WORDS: 0x9620000b 0x92026001 0x92026004 0x92826001 0x92826004 0x92226001
// EXPECT_WORDS: 0x92226004 0x92a26001 0x92a26004 0x808a6008 0x808a400a 0x92126008
// EXPECT_WORDS: 0x9212400a 0x922a6008 0x922a400a 0x921a6008 0x921a400a 0x92100000
// EXPECT_WORDS: 0xc0226004 0xc02a4000 0xc032400a 0x94100009 0x94103fff 0x91400000
// EXPECT_WORDS: 0x91480000 0x91500000 0x91580000 0x91450000 0x81800009 0x81882005
// EXPECT_WORDS: 0x81900009 0x81980009 0xa5800009 0x11048d18 0x90103ffb 0x90102400
// EXPECT_WORDS: 0x11048d15 0x90122278
int main() {
#if defined(__SPARC__)
    asm {
        cmp %o1,%o2
        cmp %o1,-5
        tst %o1
        not %o1,%o2
        not %o1
        neg %o2,%o3
        neg %o3
        inc %o1
        inc 4,%o1
        inccc %o1
        inccc 4,%o1
        dec %o1
        dec 4,%o1
        deccc %o1
        deccc 4,%o1
        btst 8,%o1
        btst %o2,%o1
        bset 8,%o1
        bset %o2,%o1
        bclr 8,%o1
        bclr %o2,%o1
        btog 8,%o1
        btog %o2,%o1
        clr %o1
        clr [%o1+4]
        clrb [%o1]
        clrh [%o1+%o2]
        mov %o1,%o2
        mov -1,%o2
        mov %y,%o0
        mov %psr,%o0
        mov %wim,%o0
        mov %tbr,%o0
        mov %asr20,%o0
        mov %o1,%y
        mov 5,%psr
        mov %o1,%wim
        mov %o1,%tbr
        mov %o1,%asr18
        set 0x12346000,%o0
        set -5,%o0
        set 1024,%o0
        set 0x12345678,%o0
    }
#endif
    return 0;
}
