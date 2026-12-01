// PDP-7 IOTs open-simh's pdp7 has no device for (Type 30D display, Type 370 light pen), the
// keyboard (no input is attached), iton (trap mode would trap every following IOT) and raw `iot`
// fields: checked by their encoding only. The block jumps over them, so none executes.
// EXPECT_WORDS: 700502 700506 700546 700602 700606 700646 700701 700702 700706
// EXPECT_WORDS: 700301 700312 700062 700000 700314 734001 741000
int main() {
#if defined(__PDP7__)
    asm {
        jmp ie_end
        dxc
        dxl
        dxs
        dyc
        dyl
        dys
        dsf
        dcf
        dlb
        ksf
        krb
        iton
        iot
        iot 0314
        iot 034001
        skp
ie_end: nop
    }
#endif
    return 0;
}
