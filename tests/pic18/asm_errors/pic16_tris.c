// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'tris' belongs to the PIC16
// EXPECT_ERROR_TEXT: in 'tris 6'
// rcc rejects this asm block: TRIS is a PIC16 instruction.
int main() {
#if defined(__PIC18__)
    asm {
        tris 6
        nop
    }
#endif
    return 0;
}
