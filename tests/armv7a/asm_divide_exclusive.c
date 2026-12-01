// EXPECT: 46
// An asm block divides with sdiv, takes the remainder with mls, and adds the result into a C
// global with a load-exclusive/store-exclusive pair, recording strex's status in a second
// global (0 means the store succeeded).
int r[2];

int main() {
    r[0] = 0;
    r[1] = 99;
    asm {
        movw r2, g_r
        movt r2, g_r
        mov r0, 100
        mov r1, 7
        sdiv r3, r0, r1
        mls r4, r3, r1, r0
        add r3, r3, r4, lsl 4
        ldrex r0, [r2]
        add r0, r0, r3
        strex r1, r0, [r2]
        str r1, [r2+4]
    }
    return r[0] + r[1] * 1000;
}
