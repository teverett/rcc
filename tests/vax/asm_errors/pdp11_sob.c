// EXPECT_ERROR_LINE: 7
// EXPECT_ERROR: unknown instruction 'sob'
// rcc rejects this asm block: SOB is the PDP-11's loop; the VAX has SOBGEQ/SOBGTR.
int main() {
#if defined(__VAX__)
    asm {
        l: sob r1,l
    }
#endif
    return 0;
}
