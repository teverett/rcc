// M16C SMOVF/SMOVB/SSTR/RMPA, BRK, INT, INTO, UND, REIT, WAIT, NOP, and db/dw.
// Assembled through an asm block; the linked image must contain these bytes in order
// (expected values from tests/isa/m16c.txt).
// EXPECT_BYTES: 0x7C 0xE8 0x7D 0xE8 0x7C 0xE9 0x7D 0xE9 0x7C 0xEA 0x7D 0xEA 0x7C 0xF1 0x7D 0xF1
// EXPECT_BYTES: 0x00 0x04 0xF6 0xFF 0xFB 0x7D 0xF3 0xEB 0xC0 0xEB 0xC5 0xEB 0xDF 0xEB 0xE0 0xEB
// EXPECT_BYTES: 0xFF 0x01 0xFF 0xFF 0x34 0x12 0xFE 0xFF
int main() {
#if defined(__M16C__)
    asm {
        smovf.b
        smovf.w
        smovb.b
        smovb.w
        sstr.b
        sstr.w
        rmpa.b
        rmpa.w
        brk
        nop
        into
        und
        reit
        wait
        int 0
        int 5
        int 31
        int 32
        int 63
        db 1, 0xff, -1
        dw 0x1234, -2
    }
#endif
    return 0;
}
