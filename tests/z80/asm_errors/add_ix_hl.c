// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'add ix' adds only bc, de, ix or sp
// rcc rejects this asm block: ADD IX,HL, which doesn't exist.
int main() {
#if defined(__Z80__)
    asm {
        nop
        add ix, hl
        nop
    }
#endif
    return 0;
}
