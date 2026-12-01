// EXPECT_ERROR_LINE: 7
// EXPECT_ERROR: takes 2 operands
// rcc rejects this asm block: MOV needs a source and a destination.
int main() {
#if defined(__PDP11__)
    asm {
        mov r1
    }
#endif
    return 0;
}
