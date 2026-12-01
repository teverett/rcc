// EXPECT: 255
// Signed/unsigned distinctions: sra vs srl, slt vs sltu, sltiu's sign-extended immediate,
// zero-extended ori/xori, srav/sllv taking only the low five bits of the count, nor, neg, li.
int r;
int main() {
#if defined(__R10000__)
    asm {
        li t0,0
        li t1,-16
        sra t3,t1,2
        li t5,-4
        bne t3,t5,al_1
        nop
        ori t0,t0,1
al_1:
        srl t3,t1,28
        li t5,15
        bne t3,t5,al_2
        nop
        ori t0,t0,2
al_2:
        li t2,1
        slt t3,t1,t2
        sltu t4,t1,t2
        bne t3,t2,al_3
        nop
        bne t4,zero,al_3
        nop
        ori t0,t0,4
al_3:
        sltiu t3,t2,-1
        li t5,1
        bne t3,t5,al_4
        nop
        ori t0,t0,8
al_4:
        ori t3,zero,0x8000
        xori t3,t3,0xFFFF
        li t5,0x7FFF
        bne t3,t5,al_5
        nop
        ori t0,t0,16
al_5:
        li t6,33
        li t2,1
        sllv t3,t2,t6
        li t5,2
        bne t3,t5,al_6
        nop
        ori t0,t0,32
al_6:
        nor t3,zero,zero
        neg t4,t3
        li t5,1
        bne t4,t5,al_7
        nop
        ori t0,t0,64
al_7:
        li t3,0x12345678
        lui t4,0x1234
        ori t4,t4,0x5678
        bne t3,t4,al_8
        nop
        ori t0,t0,128
al_8:
        la t2,g_r
        sw t0,0(t2)
    }
#endif
    return r;
}
