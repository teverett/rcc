// CJNE's carry (set when the first operand is smaller), DJNZ on a register and on a direct
// address, ACALL/LCALL/RET, PUSH/POP through the hardware stack, and MOVX through @R0/@R1.
// EXPECT: 21040
int r;

int main() {
#if defined(__MCS51__)
    asm {
        mov r2, #0
        mov r7, #5
loop1:
        inc r2
        djnz r7, loop1
        mov 0x51, #3
loop2:
        inc r2
        inc r2
        djnz 0x51, loop2
        mov a, #4
        cjne a, #9, ne
ne:
        mov a, r2
        addc a, #0
        mov r2, a
        acall twice
        lcall twice
        push acc
        mov a, #0
        pop acc
        mov p2, #0
        mov r0, #0x10
        movx @r0, a
        mov a, #0
        mov r1, #0x10
        movx a, @r1
        mov dptr, #g_r
        movx @dptr, a
        inc dptr
        mov a, #0x52
        movx @dptr, a
        sjmp out
twice:
        mov a, r2
        add a, r2
        mov r2, a
        ret
out:
    }
#endif
    return r;
}
