// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'ldax': 'h' isn't a register pair it accepts (b/d)
// rcc rejects this asm block: LDAX/STAX only go through BC or DE.
int main() {
#if defined(__8080__)
    asm {
        nop
        ldax h
        nop
    }
#endif
    return 0;
}
