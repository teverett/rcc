// EXPECT: 7
// lwl/lwr assemble a word from an unaligned address (big-endian: lwl at the lowest byte, lwr
// at the highest), and swl/swr store one; lb sign-extends where lbu doesn't.
unsigned char buf[12] = {1, 2, 3, 4, 5, 6, 7, 8, 0, 0, 0, 0};
int r;
int main() {
#if defined(__R10000__)
    asm {
        li t0,0
        la t2,g_buf
        lwl t3,1(t2)
        lwr t3,4(t2)
        li t5,0x02030405
        bne t3,t5,ua_1
        nop
        ori t0,t0,1
ua_1:
        li t4,0x11223344
        swl t4,9(t2)
        swr t4,12(t2)
        lbu t5,9(t2)
        li t6,0x11
        bne t5,t6,ua_2
        nop
        lbu t5,11(t2)
        li t6,0x33
        bne t5,t6,ua_2
        nop
        ori t0,t0,2
ua_2:
        li t4,0x80
        sb t4,0(t2)
        lb t5,0(t2)
        lbu t6,0(t2)
        subu t5,t6,t5
        li t6,256
        bne t5,t6,ua_3
        nop
        ori t0,t0,4
ua_3:
        la t2,g_r
        sw t0,0(t2)
    }
#endif
    return r;
}
