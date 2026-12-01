// EXPECT_ERROR_LINE: 7
// EXPECT_ERROR: no autodecrement deferred mode
// rcc rejects this asm block: the VAX has no @-(Rn) mode.
int main() {
#if defined(__VAX__)
    asm {
        movl @-(r1),r0
    }
#endif
    return 0;
}
