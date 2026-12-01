// 8080 MOV r,M and MOV M,r - memory addressed by HL (01 DDD 110 / 01 110 SSS).
// Assembled through an asm block; the linked image must contain these bytes in order
// (expected values from tests/isa/i8080.txt).
// EXPECT_BYTES: 0x46 0x4E 0x56 0x5E 0x66 0x6E 0x70 0x71 0x72 0x73 0x74 0x75 0x77 0x7E
int main() {
#if defined(__8080__)
    asm {
        mov b, m
        mov c, m
        mov d, m
        mov e, m
        mov h, m
        mov l, m
        mov m, b
        mov m, c
        mov m, d
        mov m, e
        mov m, h
        mov m, l
        mov m, a
        mov a, m
    }
#endif
    return 0;
}
