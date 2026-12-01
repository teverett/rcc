// MOVC A,@A+DPTR and MOVC A,@A+PC table lookups in code memory, and a JMP @A+DPTR jump table of
// AJMPs: entry 2 adds 40. Result (7 + 9 + 40) * 10 + 3.
// EXPECT: 563
int r;

int main() {
#if defined(__MCS51__)
    asm {
        mov dptr, #table
        mov a, #2
        movc a, @a+dptr
        mov r2, a
        mov a, #1
        add a, #2
        movc a, @a+pc
        sjmp pcdone
        db 5, 9
pcdone:
        add a, r2
        mov r2, a
        mov a, #4
        mov dptr, #jumps
        jmp @a+dptr
jumps:
        ajmp add10
        ajmp add20
        ajmp add40
add10:
        mov a, #10
        sjmp joined
add20:
        mov a, #20
        sjmp joined
add40:
        mov a, #40
joined:
        add a, r2
        mov b, #10
        mul ab
        add a, #3
        mov dptr, #g_r
        movx @dptr, a
        inc dptr
        mov a, b
        addc a, #0
        movx @dptr, a
        sjmp out
table:
        db 1, 4, 7, 10
out:
    }
#endif
    return r;
}
