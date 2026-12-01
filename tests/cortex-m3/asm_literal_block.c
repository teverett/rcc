// EXPECT: 43753
// An asm block reads inline constants through adr and a PC-relative ldr, moves registers through
// push/pop register lists, multiplies with umull, saturates with usat, stores two registers
// with stm, and increments a C global with a load-exclusive/store-exclusive pair (recording
// strex's status, 0 on success).
int r[4];

int main() {
    r[0] = 0;
    r[1] = 0;
    r[2] = 40;
    r[3] = 99;
    asm {
        push r4-r6, lr
        adr r1, consts
        ldr r0, [r1]
        ldr r3, [r1+4]
        adds r0, r0, r3
        ldr r3, value
        adds r0, r0, r3
        b over
    consts:
        dw 1000, 234
    value:
        dw 5
    over:
        movs r4, 1
        movs r5, 2
        movs r6, 3
        push r4-r6
        pop r1-r3
        adds r0, r0, r3
        mov r4, 0x10000
        umull r5, r6, r4, r4
        adds r0, r0, r6
        movw r1, 300
        usat r1, 8, r1
        adds r0, r0, r1
        movw r2, g_r
        movt r2, g_r
        stm r2, r0, r1
        add r2, r2, 8
        ldrex r1, [r2]
        adds r1, r1, 2
        strex r3, r1, [r2]
        str r3, [r2+4]
        pop r4-r6, lr
    }
    return r[0] + r[1] + r[2] * 1000 + r[3] * 100000;
}
