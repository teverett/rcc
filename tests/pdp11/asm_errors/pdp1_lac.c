// EXPECT_ERROR_LINE: 7
// EXPECT_ERROR: unknown instruction 'lac'
// rcc rejects this asm block: LAC is the PDP-1's and PDP-7's.
int main() {
#if defined(__PDP11__)
    asm {
        lac 100
    }
#endif
    return 0;
}
