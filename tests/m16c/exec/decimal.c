// EXPECT: 55
// DADD.B #imm: BCD 19 + 23 = 42; DSUB.B R0H,R0L: BCD 42 - 05 = 37 (0x37 = 55).
int result;
int main() {
#if defined(__M16C__)
    asm {
        mov.w 0,r0
        mov.b 0x19,r0l
        dadd.b 0x23,r0l
        mov.b 0x05,r0h
        dsub.b r0h,r0l
        mov.b 0,r0h
        mov.w r0,g_result
    }
#endif
    return result;
}
