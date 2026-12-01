// EXPECT_ERROR_LINE: 7
// EXPECT_ERROR: 8-bit index displacement 200 out of range -128..127
// rcc rejects this asm block: d8(An,Xn) displacements are signed 8-bit.
int main() {
#if defined(__68000__) && !defined(__MC68328__)
    asm {
        lea 200(a0,d1.w),a1
    }
#endif
    return 0;
}
