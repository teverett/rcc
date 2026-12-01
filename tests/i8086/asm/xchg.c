// Xchg.
// Assembled through an asm block; the linked image must contain these bytes in order
// (expected values from tests/isa/x86_8086.txt).
// EXPECT_BYTES: 0x90 0x91 0x92 0x93 0x94 0x95 0x96 0x97 0x96 0x87 0xD9 0x86 0xC4 0x87 0x50 0x02 0x87 0x50 0x02 0x86 0x0D
int main() {
#if defined(__8086__)
    asm {
        xchg ax, ax
        xchg ax, cx
        xchg ax, dx
        xchg ax, bx
        xchg ax, sp
        xchg ax, bp
        xchg ax, si
        xchg ax, di
        xchg si, ax
        xchg bx, cx
        xchg al, ah
        xchg dx, [bx+si+2]
        xchg [bx+si+2], dx
        xchg cl, [di]
    }
#endif
    return 0;
}
