// EXPECT_ERROR_LINE: 7
// EXPECT_ERROR: unknown instruction 'lac'
// rcc rejects this asm block: LAC is a PDP-7/PDP-1 instruction.
int main() {
#if defined(__VAX__)
    asm {
        lac 100
    }
#endif
    return 0;
}
