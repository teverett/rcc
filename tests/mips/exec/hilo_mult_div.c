// EXPECT: 63
// mult/multu/div/divu results through HI and LO, and mthi/mtlo round-trips.
int r;
int main() {
#if defined(__R10000__)
    asm {
        li t0,0
        li t1,-7
        li t2,3
        mult t1,t2
        mflo t3
        mfhi t4
        li t5,-21
        bne t3,t5,hl_1
        nop
        li t5,-1
        bne t4,t5,hl_1
        nop
        ori t0,t0,1
hl_1:
        li t1,-1
        li t2,2
        multu t1,t2
        mflo t3
        mfhi t4
        li t5,-2
        bne t3,t5,hl_2
        nop
        li t5,1
        bne t4,t5,hl_2
        nop
        ori t0,t0,2
hl_2:
        li t1,-7
        li t2,2
        div t1,t2
        mflo t3
        mfhi t4
        li t5,-3
        bne t3,t5,hl_3
        nop
        li t5,-1
        bne t4,t5,hl_3
        nop
        ori t0,t0,4
hl_3:
        li t1,-7
        li t2,2
        divu t1,t2
        mflo t3
        mfhi t4
        li t5,0x7FFFFFFC
        bne t3,t5,hl_4
        nop
        li t5,1
        bne t4,t5,hl_4
        nop
        ori t0,t0,8
hl_4:
        li t1,0x12345678
        mthi t1
        li t2,-42
        mtlo t2
        mfhi t3
        mflo t4
        bne t3,t1,hl_5
        nop
        ori t0,t0,16
hl_5:
        bne t4,t2,hl_6
        nop
        ori t0,t0,32
hl_6:
        la t2,g_r
        sw t0,0(t2)
    }
#endif
    return r;
}
