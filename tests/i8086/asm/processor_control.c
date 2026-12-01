// Processor control.
// Assembled through an asm block; the linked image must contain these bytes in order
// (expected values from tests/isa/x86_8086.txt).
// EXPECT_BYTES: 0xF8 0xF5 0xF9 0xFC 0xFD 0xFA 0xFB 0xF4 0x9B 0x9B 0x90 0xD8 0x07 0xDF 0x7A 0x02 0xD9 0x2E 0x34 0x12 0xD9 0xC9
int main() {
#if defined(__8086__)
    asm {
        clc
        cmc
        stc
        cld
        std
        cli
        sti
        hlt
        wait
        fwait
        nop
        esc 0, [bx]
        esc 0x3f, [bp+si+2]
        esc 13, [0x1234]
        esc 9, cx
    }
#endif
    return 0;
}
