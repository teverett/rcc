// PUSH/POP of every pair, PUSH PSW/POP PSW keeping the flags, XTHL, SPHL, XCHG and PCHL, on a real
// 8080 core. Each check that holds adds its own weight: 1 + 2 + 4 + 8 + 16 + 32 = 63.
// EXPECT: 63
int r;

int main() {
#if defined(__8080__)
    asm {
        lxi b, 0x1234
        lxi d, 0x5678
        push b
        push d
        pop b
        pop d
        mov a, b
        cpi 0x56
        jnz stk_1
        mov a, d
        cpi 0x12
        jnz stk_1
        lhld g_r
        inx h
        shld g_r
stk_1:
        stc
        mvi a, 0x99
        push psw
        xra a
        pop psw
        jnc stk_2
        cpi 0x99
        jnz stk_2
        lhld g_r
        inx h
        inx h
        shld g_r
stk_2:
        lxi h, 0x0aaa
        push h
        lxi h, 0x0bbb
        xthl
        pop d
        mov a, d
        cpi 0x0b
        jnz stk_3
        mov a, h
        cpi 0x0a
        jnz stk_3
        lhld g_r
        lxi d, 4
        dad d
        shld g_r
stk_3:
        lxi h, 0
        dad sp
        xchg
        lxi h, 0x7000
        sphl
        lxi h, 0
        dad sp
        mov a, h
        xchg
        sphl
        cpi 0x70
        jnz stk_4
        lhld g_r
        lxi d, 8
        dad d
        shld g_r
stk_4:
        lxi h, stk_5
        pchl
        jmp stk_6
stk_5:
        lhld g_r
        lxi d, 16
        dad d
        shld g_r
stk_6:
        lxi d, 0x0102
        lxi h, 0x0304
        xchg
        mov a, l
        cpi 0x02
        jnz stk_7
        mov a, e
        cpi 0x04
        jnz stk_7
        lhld g_r
        lxi d, 32
        dad d
        shld g_r
stk_7:
    }
#endif
    return r;
}
