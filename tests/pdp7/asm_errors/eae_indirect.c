// Bit 4 of an EAE word is the signed form.
// EXPECT_ERROR: 'lrs' (EAE) has no indirect form
// EXPECT_ERROR_LINE: 7
int main() {
#if defined(__PDP7__)
    asm {
        lrs i 3
    }
#endif
    return 0;
}
