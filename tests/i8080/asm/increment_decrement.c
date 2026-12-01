// 8080 INR/DCR on every register and M.
// Assembled through an asm block; the linked image must contain these bytes in order
// (expected values from tests/isa/i8080.txt).
// EXPECT_BYTES: 0x04 0x05 0x0C 0x0D 0x14 0x15 0x1C 0x1D 0x24 0x25 0x2C 0x2D 0x34 0x35 0x3C 0x3D
int main() {
#if defined(__8080__)
    asm {
        inr b
        dcr b
        inr c
        dcr c
        inr d
        dcr d
        inr e
        dcr e
        inr h
        dcr h
        inr l
        dcr l
        inr m
        dcr m
        inr a
        dcr a
    }
#endif
    return 0;
}
