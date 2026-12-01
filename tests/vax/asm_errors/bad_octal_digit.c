// EXPECT_ERROR_LINE: 7
// EXPECT_ERROR: isn't a valid octal number
// rcc rejects this asm block: a leading 0 makes the number octal, and 8 and 9 aren't octal digits.
int main() {
#if defined(__VAX__)
    asm {
        movl #089,r0
    }
#endif
    return 0;
}
