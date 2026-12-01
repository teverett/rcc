// Floating-point arithmetic, multiply-add, rounding, conversion, compare and FPSCR instructions.
// Assembled through an asm block; the linked image must contain these big-endian instruction
// words in order (expected values from tests/isa/powerpc.txt).
// EXPECT_WORDS: 0xFC22182A 0xFC22182B 0xFFE0882A 0xEC22182A 0xEC22182B 0xEFE0882A 0xFC221828 0xFC221829
// EXPECT_WORDS: 0xFFE08828 0xEC221828 0xEC221829 0xEFE08828 0xFC221824 0xFC221825 0xFFE08824 0xEC221824
// EXPECT_WORDS: 0xEC221825 0xEFE08824 0xFC2200F2 0xFC2200F3 0xFFE00472 0xEC2200F2 0xEC2200F3 0xEFE00472
// EXPECT_WORDS: 0xFC2220FA 0xFC2220FB 0xFFE04C7A 0xEC2220FA 0xEC2220FB 0xEFE04C7A 0xFC2220F8 0xFC2220F9
// EXPECT_WORDS: 0xFFE04C78 0xEC2220F8 0xEC2220F9 0xEFE04C78 0xFC2220FE 0xFC2220FF 0xFFE04C7E 0xEC2220FE
// EXPECT_WORDS: 0xEC2220FF 0xEFE04C7E 0xFC2220FC 0xFC2220FD 0xFFE04C7C 0xEC2220FC 0xEC2220FD 0xEFE04C7C
// EXPECT_WORDS: 0xFC2220EE 0xFC2220EF 0xFC201210 0xFC201211 0xFFE00210 0xFC201090 0xFC201091 0xFFE00090
// EXPECT_WORDS: 0xFC201110 0xFC201111 0xFFE00110 0xFC201050 0xFC201051 0xFFE00050 0xFC201018 0xFC201019
// EXPECT_WORDS: 0xFFE00018 0xFC20101C 0xFC20101D 0xFFE0001C 0xFC20101E 0xFC20101F 0xFFE0001E 0xFC20102C
// EXPECT_WORDS: 0xFC20102D 0xEC20102C 0xEC20102D 0xEC201030 0xEC201031 0xFC201034 0xFC201035 0xFC011000
// EXPECT_WORDS: 0xFF9F0000 0xFC011040 0xFF9F0040 0xFC20048E 0xFFE0008C 0xFC00004C 0xFDFE0D8E 0xFF80F10C
// EXPECT_WORDS: 0xFC20048F 0xFFE0008D 0xFC00004D 0xFDFE0D8F 0xFF80F10D 0xFC02FD8E 0xFC00010C 0xFC9C0080
// EXPECT_WORDS: 0xFF800080
int main() {
#if defined(__POWERPC__)
    asm {
        fadd f1,f2,f3
        fadd. f1,f2,f3
        fadd f31,f0,f17
        fadds f1,f2,f3
        fadds. f1,f2,f3
        fadds f31,f0,f17
        fsub f1,f2,f3
        fsub. f1,f2,f3
        fsub f31,f0,f17
        fsubs f1,f2,f3
        fsubs. f1,f2,f3
        fsubs f31,f0,f17
        fdiv f1,f2,f3
        fdiv. f1,f2,f3
        fdiv f31,f0,f17
        fdivs f1,f2,f3
        fdivs. f1,f2,f3
        fdivs f31,f0,f17
        fmul f1,f2,f3
        fmul. f1,f2,f3
        fmul f31,f0,f17
        fmuls f1,f2,f3
        fmuls. f1,f2,f3
        fmuls f31,f0,f17
        fmadd f1,f2,f3,f4
        fmadd. f1,f2,f3,f4
        fmadd f31,f0,f17,f9
        fmadds f1,f2,f3,f4
        fmadds. f1,f2,f3,f4
        fmadds f31,f0,f17,f9
        fmsub f1,f2,f3,f4
        fmsub. f1,f2,f3,f4
        fmsub f31,f0,f17,f9
        fmsubs f1,f2,f3,f4
        fmsubs. f1,f2,f3,f4
        fmsubs f31,f0,f17,f9
        fnmadd f1,f2,f3,f4
        fnmadd. f1,f2,f3,f4
        fnmadd f31,f0,f17,f9
        fnmadds f1,f2,f3,f4
        fnmadds. f1,f2,f3,f4
        fnmadds f31,f0,f17,f9
        fnmsub f1,f2,f3,f4
        fnmsub. f1,f2,f3,f4
        fnmsub f31,f0,f17,f9
        fnmsubs f1,f2,f3,f4
        fnmsubs. f1,f2,f3,f4
        fnmsubs f31,f0,f17,f9
        fsel f1,f2,f3,f4
        fsel. f1,f2,f3,f4
        fabs f1,f2
        fabs. f1,f2
        fabs f31,f0
        fmr f1,f2
        fmr. f1,f2
        fmr f31,f0
        fnabs f1,f2
        fnabs. f1,f2
        fnabs f31,f0
        fneg f1,f2
        fneg. f1,f2
        fneg f31,f0
        frsp f1,f2
        frsp. f1,f2
        frsp f31,f0
        fctiw f1,f2
        fctiw. f1,f2
        fctiw f31,f0
        fctiwz f1,f2
        fctiwz. f1,f2
        fctiwz f31,f0
        fsqrt f1,f2
        fsqrt. f1,f2
        fsqrts f1,f2
        fsqrts. f1,f2
        fres f1,f2
        fres. f1,f2
        frsqrte f1,f2
        frsqrte. f1,f2
        fcmpu cr0,f1,f2
        fcmpu cr7,f31,f0
        fcmpo cr0,f1,f2
        fcmpo cr7,f31,f0
        mffs f1
        mtfsb0 31
        mtfsb1 0
        mtfsf 255,f1
        mtfsfi cr7,15
        mffs. f1
        mtfsb0. 31
        mtfsb1. 0
        mtfsf. 255,f1
        mtfsfi. cr7,15
        mtfsf 1,f31
        mtfsfi cr0,0
        mcrfs cr1,cr7
        mcrfs cr7,cr0
    }
#endif
    return 0;
}
