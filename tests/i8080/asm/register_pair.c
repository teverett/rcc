// 8080 INX/DCX/DAD on B/D/H/SP.
// Assembled through an asm block; the linked image must contain these bytes in order
// (expected values from tests/isa/i8080.txt).
// EXPECT_BYTES: 0x03 0x0B 0x09 0x13 0x1B 0x19 0x23 0x2B 0x29 0x33 0x3B 0x39
int main() {
#if defined(__8080__)
    asm {
        inx b
        dcx b
        dad b
        inx d
        dcx d
        dad d
        inx h
        dcx h
        dad h
        inx sp
        dcx sp
        dad sp
    }
#endif
    return 0;
}
