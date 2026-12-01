// PDP-8 iac.
// EXPECT_ERROR: unknown instruction 'iac'
// EXPECT_ERROR_LINE: 7
int main() {
#if defined(__PDP7__)
    asm {
        iac
    }
#endif
    return 0;
}
