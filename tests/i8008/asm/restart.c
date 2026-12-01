// 8008 RST (00 AAA 101), by vector number and by vector address.
// Assembled through an asm block; the linked image must contain these bytes in order
// (expected values from tests/isa/i8008.txt).
// EXPECT_BYTES: 0x05 0x0D 0x15 0x1D 0x25 0x2D 0x35 0x3D 0x0D 0x15 0x1D 0x25 0x2D 0x35 0x3D
int main() {
#if defined(__8008__)
    asm {
        rst 0
        rst 1
        rst 2
        rst 3
        rst 4
        rst 5
        rst 6
        rst 7
        rst 8
        rst 16
        rst 24
        rst 32
        rst 40
        rst 48
        rst 56
    }
#endif
    return 0;
}
