// MCS-51 db/dw/ds, equates, number formats and expressions.
// Assembled through an asm block; the linked image must contain these bytes in order
// (expected values from tests/isa/mcs51.txt).
// EXPECT_BYTES: 0x01 0xFF 0xFF 0x48 0x69 0x7A 0x12 0x34 0x00 0x05 0x00 0x00 0x00 0x00 0xE5 0x30 0x75 0x31 0x10 0x74 0xFF 0x74 0x05 0x74
// EXPECT_BYTES: 0x41 0x74 0xFF 0xE6 0x74 0x08
int main() {
#if defined(__MCS51__)
    asm {
        db 1, 0xff, -1, "Hi", 'z'
        dw 0x1234, 5
        ds 3
        nop
        k3 equ 0x30
        mov a, k3
        k4 = 0x30
        mov k4+1, #k4-0x20
        mov a, #0FFh
        mov a, #0b101
        mov a, #'A'
        mov a, #-1
        MOV A, @R0
        mov a, #(3+4)-~0
    }
#endif
    return 0;
}
