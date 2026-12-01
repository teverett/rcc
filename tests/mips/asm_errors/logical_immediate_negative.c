// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'andi' immediate -1 out of 0..65535
// rcc rejects this asm block: a negative andi immediate (zero-extended field).
int x;
int main() {
#if defined(__R10000__)
    asm {
        andi t0,t1,-1
        nop
    }
#endif
    return 0;
}
