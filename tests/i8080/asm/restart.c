// 8080 RST 0-7, by vector number and by address.
// Assembled through an asm block; the linked image must contain these bytes in order
// (expected values from tests/isa/i8080.txt).
// EXPECT_BYTES: 0xC7 0xCF 0xD7 0xDF 0xE7 0xEF 0xF7 0xFF 0xCF 0xD7 0xFF
int main() {
#if defined(__8080__)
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
        rst 56
    }
#endif
    return 0;
}
