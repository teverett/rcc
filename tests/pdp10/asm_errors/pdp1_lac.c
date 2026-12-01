// EXPECT_ERROR_LINE: 7
// EXPECT_ERROR: unknown instruction 'lac'
// rcc rejects this asm block: LAC is the PDP-1/PDP-7 load-accumulator; the PDP-10 uses MOVE.
int main() {
#if defined(__PDP10__)
    asm {
        lac 0100
    }
#endif
    return 0;
}
