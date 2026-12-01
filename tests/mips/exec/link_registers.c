// EXPECT: 7
// bal and an untaken bltzal both write the address after their delay slot into ra, and jalr
// writes it into the named register.
int r;
int main() {
#if defined(__R10000__)
    asm {
        li t0,0
        bal lr_a
        nop
lr_a:
        la t4,lr_a
        bne ra,t4,lr_1
        nop
        ori t0,t0,1
lr_1:
        li t5,1
        bltzal t5,lr_never
        nop
lr_b:
        la t4,lr_b
        bne ra,t4,lr_2
        nop
        ori t0,t0,2
lr_2:
        la t6,lr_c
        jalr s0,t6
        nop
lr_c:
        bne s0,t6,lr_never
        nop
        ori t0,t0,4
lr_never:
        la t2,g_r
        sw t0,0(t2)
    }
#endif
    return r;
}
