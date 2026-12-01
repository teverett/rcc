// EXPECT_ERROR_LINE: 9
// EXPECT_ERROR: 'org' moved the code address back over already-assembled code
// EXPECT_ERROR_TEXT: in 'nop'
// rcc rejects this asm block: after 'org 0', the next instruction would land on code already placed.
int main() {
#if defined(__PIC18__)
    asm {
        org 0
        nop
    }
#endif
    return 0;
}
