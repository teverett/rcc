// Inc dec.
// Assembled through an asm block; the linked image must contain these bytes in order
// (expected values from tests/isa/x86_8086.txt).
// EXPECT_BYTES: 0x40 0x48 0x41 0x49 0x42 0x4A 0x43 0x4B 0x44 0x4C 0x45 0x4D 0x46 0x4E 0x47 0x4F 0xFE 0xC1 0xFE 0x00 0xFF 0x46 0x02 0xFE
// EXPECT_BYTES: 0xC9 0xFE 0x08 0xFF 0x4E 0x02
int main() {
#if defined(__8086__)
    asm {
        inc ax
        dec ax
        inc cx
        dec cx
        inc dx
        dec dx
        inc bx
        dec bx
        inc sp
        dec sp
        inc bp
        dec bp
        inc si
        dec si
        inc di
        dec di
        inc cl
        inc byte [bx+si]
        inc word [bp+2]
        dec cl
        dec byte [bx+si]
        dec word [bp+2]
    }
#endif
    return 0;
}
