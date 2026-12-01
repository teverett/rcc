// EXPECT_ERROR_LINE: 7
// EXPECT_ERROR: instruction name 'add' used as an operand
// rcc rejects this asm block: An instruction name isn't an address.
int main() {
#if defined(__PDP10__)
    asm {
        move 1,add
    }
#endif
    return 0;
}
