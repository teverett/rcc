// Z80 General-purpose arithmetic and CPU control.
// Every form of the group through an asm block; the linked image must contain these bytes in order
// (expected values from tests/isa/z80.txt).
// EXPECT_BYTES: 0x27 0x2F 0xED 0x44 0x3F 0x37 0x00 0x76 0xF3 0xFB 0xED 0x46 0xED 0x56 0xED 0x5E
int main() {
#if defined(__Z80__)
    asm {
        daa
        cpl
        neg
        ccf
        scf
        nop
        halt
        di
        ei
        im 0
        im 1
        im 2
    }
#endif
    return 0;
}
