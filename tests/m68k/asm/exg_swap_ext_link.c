// MC68000 EXG, SWAP, EXT, LINK and UNLK.
// Assembled through an asm block; the linked image must contain these bytes in order
// (expected values from tests/isa/m68k.txt).
// EXPECT_BYTES: 0xC3 0x42 0xC3 0x4A 0xC7 0x8C 0xC7 0x8C 0xC1 0x47 0x48 0x45 0x48 0x40 0x48 0x82 0x48 0xC2 0x48 0x87
// EXPECT_BYTES: 0x4E 0x56 0xFF 0xF0 0x4E 0x50 0x7F 0xFF 0x4E 0x5E
int main() {
#if defined(__68000__) && !defined(__MC68328__)
    asm {
        exg d1,d2
        exg a1,a2
        exg d3,a4
        exg a4,d3
        exg.l d0,d7
        swap d5
        swap.w d0
        ext.w d2
        ext.l d2
        ext d7
        link a6,#-16
        link.w a0,#0x7fff
        unlk a6
    }
#endif
    return 0;
}
