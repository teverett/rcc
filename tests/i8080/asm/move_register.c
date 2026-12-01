// 8080 MOV r1,r2 between the seven 8-bit registers (01 DDD SSS).
// Assembled through an asm block; the linked image must contain these bytes in order
// (expected values from tests/isa/i8080.txt).
// EXPECT_BYTES: 0x40 0x41 0x42 0x43 0x44 0x45 0x47 0x48 0x49 0x4A 0x4B 0x4C 0x4D 0x4F 0x50 0x51 0x52 0x53 0x54 0x55 0x57 0x58 0x59 0x5A
// EXPECT_BYTES: 0x5B 0x5C 0x5D 0x5F 0x60 0x61 0x62 0x63 0x64 0x65 0x67 0x68 0x69 0x6A 0x6B 0x6C 0x6D 0x6F 0x78 0x79 0x7A 0x7B 0x7C 0x7D
// EXPECT_BYTES: 0x7F 0x78
int main() {
#if defined(__8080__)
    asm {
        mov b, b
        mov b, c
        mov b, d
        mov b, e
        mov b, h
        mov b, l
        mov b, a
        mov c, b
        mov c, c
        mov c, d
        mov c, e
        mov c, h
        mov c, l
        mov c, a
        mov d, b
        mov d, c
        mov d, d
        mov d, e
        mov d, h
        mov d, l
        mov d, a
        mov e, b
        mov e, c
        mov e, d
        mov e, e
        mov e, h
        mov e, l
        mov e, a
        mov h, b
        mov h, c
        mov h, d
        mov h, e
        mov h, h
        mov h, l
        mov h, a
        mov l, b
        mov l, c
        mov l, d
        mov l, e
        mov l, h
        mov l, l
        mov l, a
        mov a, b
        mov a, c
        mov a, d
        mov a, e
        mov a, h
        mov a, l
        mov a, a
        MOV A,B
    }
#endif
    return 0;
}
