// Xlat lea lds les lahf sahf pushf popf.
// Assembled through an asm block; the linked image must contain these bytes in order
// (expected values from tests/isa/x86_8086.txt).
// EXPECT_BYTES: 0xD7 0xD7 0x8D 0x00 0x8D 0x46 0xFE 0x8D 0x85 0x00 0x02 0x8D 0x06 0x34 0x12 0xC5 0x37 0xC5 0x7E 0x08 0xC4 0x3E 0x10 0x00
// EXPECT_BYTES: 0xC4 0x1C 0x9F 0x9E 0x9C 0x9D
int main() {
#if defined(__8086__)
    asm {
        xlat
        xlatb
        lea ax, [bx+si]
        lea ax, [bp-2]
        lea ax, [di+0x200]
        lea ax, [0x1234]
        lds si, [bx]
        lds di, [bp+8]
        les di, [0x10]
        les bx, dword [si]
        lahf
        sahf
        pushf
        popf
    }
#endif
    return 0;
}
