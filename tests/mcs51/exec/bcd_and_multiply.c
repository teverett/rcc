// DA A after BCD additions (0x38+0x45 -> 0x83; 0x99+0x01 -> 0x00 with carry), MUL AB's 16-bit
// product (200*200 = 0x9C40) and DIV AB's quotient/remainder (251/7 = 35 r 6).
// EXPECT: 23433
int r;

int main() {
#if defined(__MCS51__)
    asm {
        mov a, #0x38
        add a, #0x45
        da a
        mov r2, a
        mov a, #0x99
        add a, #0x01
        da a
        mov a, #0
        addc a, #0
        add a, r2
        mov r2, a
        mov a, #200
        mov b, #200
        mul ab
        add a, b
        add a, r2
        mov r2, a
        mov a, #251
        mov b, #7
        div ab
        add a, b
        add a, r2
        mov dptr, #g_r
        movx @dptr, a
        inc dptr
        mov a, #0x5B
        movx @dptr, a
    }
#endif
    return r;
}
