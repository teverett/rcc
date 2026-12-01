// PDP-1 lio: the PDP-7 has no in-out register.
// EXPECT_ERROR: unknown instruction 'lio'
// EXPECT_ERROR_LINE: 7
int main() {
#if defined(__PDP7__)
    asm {
        lio 0100
    }
#endif
    return 0;
}
