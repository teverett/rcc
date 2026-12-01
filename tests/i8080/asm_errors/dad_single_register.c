// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'dad': 'a' isn't a register pair it accepts (b/d/h/sp)
// rcc rejects this asm block: DAD takes a register pair.
int main() {
#if defined(__8080__)
    asm {
        nop
        dad a
        nop
    }
#endif
    return 0;
}
