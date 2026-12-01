// EXPECT: 4098
// ADD/ADC carry and SUB/SBB borrow chains, NEG, ABS: 0xFFFF + 1 carries into the high word
// (r1 = 2); 2 - 3 borrows (r1 = -1) into 0 - 0 - borrow (r0 = 0xFFFF); NEG gives 1, ABS 1.
int result;
int main() {
#if defined(__M16C__)
    asm {
        mov.w 0xffff,r0
        mov.w 1,r1
        add.w 1,r0
        adc.w 0,r1
        sub.w 3,r1
        sbb.w 0,r0
        neg.w r0
        abs.w r1
        add.w r1,r0
        shl.w 8,r0
        shl.w 3,r0
        add.w 2,r0
        mov.w r0,g_result
    }
#endif
    return result;
}
