// 8008 INP (ports 0-7, 01 00M MM1) and OUT (ports 8-31, 01 RRM MM1).
// Assembled through an asm block; the linked image must contain these bytes in order
// (expected values from tests/isa/i8008.txt).
// EXPECT_BYTES: 0x41 0x43 0x45 0x47 0x49 0x4B 0x4D 0x4F 0x41 0x43 0x45 0x47 0x49 0x4B 0x4D 0x4F 0x51 0x53 0x55 0x57 0x59 0x5B 0x5D 0x5F
// EXPECT_BYTES: 0x61 0x63 0x65 0x67 0x69 0x6B 0x6D 0x6F 0x71 0x73 0x75 0x77 0x79 0x7B 0x7D 0x7F
int main() {
#if defined(__8008__)
    asm {
        inp 0
        inp 1
        inp 2
        inp 3
        inp 4
        inp 5
        inp 6
        inp 7
        in 0
        in 1
        in 2
        in 3
        in 4
        in 5
        in 6
        in 7
        out 8
        out 9
        out 10
        out 11
        out 12
        out 13
        out 14
        out 15
        out 16
        out 17
        out 18
        out 19
        out 20
        out 21
        out 22
        out 23
        out 24
        out 25
        out 26
        out 27
        out 28
        out 29
        out 30
        out 31
    }
#endif
    return 0;
}
