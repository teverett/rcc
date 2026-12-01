// EXPECT_ERROR_LINE: 9
// EXPECT_ERROR: 'b' in the delay slot of 'beq' is unpredictable
// rcc rejects this asm block: a branch in another branch's delay slot.
int x;
int main() {
#if defined(__R10000__)
    asm {
        beq t0,t1,ds_x
        b ds_x
        nop
ds_x:
        nop
    }
#endif
    return 0;
}
