// EXPECT_ERROR_LINE: 7
// EXPECT_ERROR: unknown instruction 'dzm'
// rcc rejects this asm block: DZM is a PDP-1/PDP-7 instruction.
int main() {
#if defined(__VAX__)
    asm {
        dzm 100
    }
#endif
    return 0;
}
