// EXPECT: 66
// An asm block walks a C array with X post-increment and pre-decrement, Z displacement
// (std/ldd), movw, adiw/sbiw and push/pop, and leaves 11 + 33 + 22 in a C global.
char buf[8];
int r;

int main() {
    r = 0;
    asm {
        ldiw r26, g_buf
        ldi r16, 11
        st ai (r26), r16
        ldi r16, 22
        st ai (r26), r16
        movw r30, r26
        ldi r16, 33
        std 3(r30), r16
        sbiw r30, 2
        ld r17, (r30)
        ldd r18, 5(r30)
        adiw r26, 1
        ld r19, -(r26)
        ld r19, -(r26)
        push r17
        push r18
        pop r20
        pop r21
        add r20, r21
        add r20, r19
        sts g_r, r20
    }
    return r;
}
