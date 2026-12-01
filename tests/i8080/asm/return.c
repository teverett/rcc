// 8080 RET and the eight conditional returns.
// Assembled through an asm block; the linked image must contain these bytes in order
// (expected values from tests/isa/i8080.txt).
// EXPECT_BYTES: 0xC9 0xC0 0xC8 0xD0 0xD8 0xE0 0xE8 0xF0 0xF8
int main() {
#if defined(__8080__)
    asm {
        ret
        rnz
        rz
        rnc
        rc
        rpo
        rpe
        rp
        rm
    }
#endif
    return 0;
}
