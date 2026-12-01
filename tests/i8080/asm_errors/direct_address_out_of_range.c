// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'sta': address 0x10000 is outside the 8080's 64KB address space
// rcc rejects this asm block: the 8080 addresses 64KB.
int main() {
#if defined(__8080__)
    asm {
        nop
        sta 0x10000
        nop
    }
#endif
    return 0;
}
