// `i` without an instruction.
// EXPECT_ERROR: 'i' must follow an instruction
// EXPECT_ERROR_LINE: 7
int main() {
#if defined(__PDP7__)
    asm {
        i 0100
    }
#endif
    return 0;
}
