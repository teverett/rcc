// EXPECT_ERROR_LINE: 7
// EXPECT_ERROR: isn't a PDP-11/70 instruction
// rcc rejects this asm block: MOVC is from the Commercial Instruction Set option.
int main() {
#if defined(__PDP11__)
    asm {
        movc
    }
#endif
    return 0;
}
