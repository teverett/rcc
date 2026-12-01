// EXPECT_ERROR_LINE: 7
// EXPECT_ERROR: SP can't hold a quadword-sized operand
// rcc rejects this asm block: a quadword in SP would need SP and PC.
int main() {
#if defined(__VAX__)
    asm {
        movq sp,r0
    }
#endif
    return 0;
}
