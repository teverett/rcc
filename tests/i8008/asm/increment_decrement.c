// 8008 INr/DCr on B, C, D, E, H, L (00 DDD 000 / 00 DDD 001).
// Assembled through an asm block; the linked image must contain these bytes in order
// (expected values from tests/isa/i8008.txt).
// EXPECT_BYTES: 0x08 0x10 0x18 0x20 0x28 0x30 0x09 0x11 0x19 0x21 0x29 0x31 0x08 0x10 0x18 0x20 0x28 0x30 0x09 0x11 0x19 0x21 0x29 0x31
int main() {
#if defined(__8008__)
    asm {
        inb
        inc
        ind
        ine
        inh
        inl
        dcb
        dcc
        dcd
        dce
        dch
        dcl
        inr b
        inr c
        inr d
        inr e
        inr h
        inr l
        dcr b
        dcr c
        dcr d
        dcr e
        dcr h
        dcr l
    }
#endif
    return 0;
}
