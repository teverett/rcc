// RLC/RRC/RAL/RAR, CMA, STC/CMC and the logical and compare group on a real 8080 core.
// 0x81 RLC = 0x03 (carry 1); RAR = 0x81; RRC = 0xc0; RAL with carry cleared = 0x80; CMA = 0x7f;
// XRA/ORA/ANA B (0x0f) leave 0x0f, which CMP B finds equal. Then 0x7f ADD B, STC, SBB B (borrowing),
// SBB B, ADD B, ADD B = 0x8d.
// EXPECT: 141
unsigned char r;

int main() {
#if defined(__8080__)
    asm {
        mvi a, 0x81
        rlc
        rar
        rrc
        stc
        cmc
        ral
        cma
        mvi b, 0x0f
        mov c, a
        xra b
        ora b
        ana b
        cmp b
        jnz rl_bad
        mov a, c
        add b
        stc
        sbb b
        sbb b
        add b
        add b
        sta g_r
        jmp rl_done
rl_bad:
        xra a
        sta g_r
rl_done:
    }
#endif
    return r;
}
