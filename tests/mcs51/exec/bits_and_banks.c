// Bit operations on the bit-addressable area and the carry (SETB/CLR/CPL, ANL/ORL C,/bit,
// MOV C,bit / bit,C, JB/JNB/JBC), and register-bank switching through PSW's RS0: R0 of bank 1
// is internal RAM 0x08, readable directly as address 8.
// EXPECT: 2324
int r;

int main() {
#if defined(__MCS51__)
    asm {
        mov 0x20, #0
        setb 0x20.0
        setb 0x20.3
        cpl 0x20.3
        cpl 0x20.5
        mov c, 0x20.0
        anl c, /0x20.3
        mov 0x20.7, c
        clr c
        orl c, /0x20.0
        mov 0x20.6, c
        jbc 0x20.5, cleared
        sjmp fail
cleared:
        jb 0x20.5, fail
        jnb 0x20.7, fail
        setb rs0
        mov r0, #0x52
        clr rs0
        mov r0, #0x11
        mov a, 8
        add a, r0
        add a, 0x20
        mov b, #10
        mul ab
        mov r2, a
        mov r3, b
        mov dptr, #g_r
        mov a, r2
        add a, #0x2C
        movx @dptr, a
        inc dptr
        mov a, r3
        addc a, #0
        movx @dptr, a
        sjmp done
fail:
        mov dptr, #g_r
        mov a, #0xFF
        movx @dptr, a
        inc dptr
        movx @dptr, a
done:
    }
#endif
    return r;
}
