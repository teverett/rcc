// Push pop.
// Assembled through an asm block; the linked image must contain these bytes in order
// (expected values from tests/isa/x86_8086.txt).
// EXPECT_BYTES: 0x50 0x58 0x51 0x59 0x52 0x5A 0x53 0x5B 0x54 0x5C 0x55 0x5D 0x56 0x5E 0x57 0x5F 0x06 0x0E 0x16 0x1E 0x07 0x17 0x1F 0xFF
// EXPECT_BYTES: 0x37 0x8F 0x07 0xFF 0x76 0x06 0x8F 0x46 0x06 0xFF 0x36 0x34 0x12 0x8F 0x06 0x34 0x12 0xFF 0x34
int main() {
#if defined(__8086__)
    asm {
        push ax
        pop ax
        push cx
        pop cx
        push dx
        pop dx
        push bx
        pop bx
        push sp
        pop sp
        push bp
        pop bp
        push si
        pop si
        push di
        pop di
        push es
        push cs
        push ss
        push ds
        pop es
        pop ss
        pop ds
        push word [bx]
        pop word [bx]
        push word [bp+6]
        pop word [bp+6]
        push word [0x1234]
        pop word [0x1234]
        push [si]
    }
#endif
    return 0;
}
