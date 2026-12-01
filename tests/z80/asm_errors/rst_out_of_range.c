// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'rst': 64 isn't a restart address
// rcc rejects this asm block: a restart address that doesn't exist.
int main() {
#if defined(__Z80__)
    asm {
        nop
        rst 0x40
        nop
    }
#endif
    return 0;
}
