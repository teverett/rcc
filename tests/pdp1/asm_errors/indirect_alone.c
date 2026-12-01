// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'i' must follow an instruction
// rcc rejects this asm block: i is the indirect bit of an instruction.
int main() {
#if defined(__PDP1__)
    asm {
        cla
        i 0100
        hlt
    }
#endif
    return 0;
}
