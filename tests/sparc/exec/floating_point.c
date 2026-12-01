// EXPECT: 255
// The floating-point unit, enabled through PSR.EF: single and double arithmetic, int/float
// conversions, fcmps feeding an FBfcc (with the instruction V8 requires between them), square
// root, negate/absolute value, LDDF/STDF and the FSR round trip.
int fb[8] = { 0x3FC00000, 0x40100000, 0, 0, 7, 0, 0, 0 };
int fd[4];
int r;
int main() {
#if defined(__SPARC__)
    asm {
        mov 0,%g7
        rd %psr,%g1
        set 0x1000,%g2
        or %g1,%g2,%g1
        wr %g1,0,%psr
        nop
        nop
        nop
        set g_fb,%g1
        ld [%g1],%f0
        ld [%g1+4],%f1
        fadds %f0,%f1,%f2
        st %f2,[%g1+8]
        ld [%g1+8],%g2
        set 0x40700000,%g3
        cmp %g2,%g3
        bne fp_1
        nop
        or %g7,1,%g7
    fp_1:
        fmuls %f0,%f1,%f2
        st %f2,[%g1+8]
        ld [%g1+8],%g2
        set 0x40580000,%g3
        cmp %g2,%g3
        bne fp_2
        nop
        or %g7,2,%g7
    fp_2:
        ld [%g1+16],%f3
        fitos %f3,%f4
        fadds %f4,%f4,%f4
        fstoi %f4,%f5
        st %f5,[%g1+8]
        ld [%g1+8],%g2
        cmp %g2,14
        bne fp_3
        nop
        or %g7,4,%g7
    fp_3:
        fcmps %f0,%f1
        nop
        fbl fp_4a
        nop
        ba fp_4
        nop
    fp_4a:
        fcmpes %f1,%f1
        nop
        fbne fp_4
        nop
        or %g7,8,%g7
    fp_4:
        fsqrts %f1,%f6
        fcmps %f6,%f0
        nop
        fbne fp_5
        nop
        or %g7,16,%g7
    fp_5:
        fstod %f0,%f8
        fstod %f1,%f10
        faddd %f8,%f10,%f12
        set g_fd,%g4
        add %g4,7,%g4
        andn %g4,7,%g4
        std %f12,[%g4]
        ldd [%g4],%f14
        fdtos %f14,%f16
        st %f16,[%g1+8]
        ld [%g1+8],%g2
        set 0x40700000,%g3
        cmp %g2,%g3
        bne fp_6
        nop
        or %g7,32,%g7
    fp_6:
        fnegs %f0,%f17
        fabss %f17,%f18
        fcmps %f18,%f0
        nop
        fbne fp_7
        nop
        fdivs %f1,%f0,%f19
        fcmps %f19,%f0
        nop
        fbne fp_7
        nop
        or %g7,64,%g7
    fp_7:
        st %fsr,[%g1+8]
        ld [%g1+8],%fsr
        ld [%g1+8],%g2
        st %fsr,[%g1+12]
        ld [%g1+12],%g3
        cmp %g2,%g3
        bne fp_8
        nop
        or %g7,128,%g7
    fp_8:
        set g_r,%g1
        st %g7,[%g1]
    }
#endif
    return r;
}
