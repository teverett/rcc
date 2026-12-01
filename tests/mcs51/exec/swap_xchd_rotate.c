// SWAP A, XCH, XCHD with @R0 on internal RAM, RL/RR/RLC/RRC, CPL A and INC/DEC on @Ri and Rn.
// EXPECT: 5107
int r;

int main() {
#if defined(__MCS51__)
    asm {
        mov a, #0x12
        swap a
        mov r1, a
        mov 0x50, #0xAB
        mov r0, #0x50
        mov a, #0xCD
        xchd a, @r0
        mov r2, a
        mov a, @r0
        xch a, r2
        add a, r2
        add a, r1
        rl a
        rr a
        clr c
        rlc a
        rrc a
        cpl a
        cpl a
        inc @r0
        dec r2
        mov r3, a
        mov a, @r0
        add a, r2
        add a, r3
        mov dptr, #g_r
        movx @dptr, a
        inc dptr
        mov a, #0x13
        movx @dptr, a
    }
#endif
    return r;
}
