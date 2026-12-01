// 8080 LXI on each register pair B/D/H/SP, with 16-bit and negative data.
// Assembled through an asm block; the linked image must contain these bytes in order
// (expected values from tests/isa/i8080.txt).
// EXPECT_BYTES: 0x01 0x34 0x12 0x11 0x34 0x12 0x21 0x34 0x12 0x31 0x34 0x12 0x21 0xFF 0xFF 0x11 0x00 0x80 0x31 0xFF 0xFF 0x31 0x00 0x01
int main() {
#if defined(__8080__)
    asm {
        lxi b, 0x1234
        lxi d, 0x1234
        lxi h, 0x1234
        lxi sp, 0x1234
        lxi h, -1
        lxi d, -32768
        lxi sp, 65535
        Lxi SP, 0x100
    }
#endif
    return 0;
}
