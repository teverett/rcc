// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'lxi': 'hl' isn't a register pair it accepts (b/d/h/sp)
// rcc rejects this asm block: Intel names a pair by its first register.
int main() {
#if defined(__8080__)
    asm {
        nop
        lxi hl, 0
        nop
    }
#endif
    return 0;
}
