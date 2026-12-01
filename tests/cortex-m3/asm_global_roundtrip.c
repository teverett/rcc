// EXPECT: 2805
// An asm block walks C globals with post-indexed, pre-indexed (writeback), register-offset and
// dual loads/stores, sign- and zero-extending byte and halfword loads along the way.
int g[4];
short h[2];
char c[4];

int main() {
    g[0] = 7;
    g[1] = -3;
    g[2] = 0;
    g[3] = 0;
    h[0] = -2;
    h[1] = 300;
    c[0] = -1;
    c[1] = 5;
    asm {
        movw r1, g_g
        movt r1, g_g
        ldr r0, [r1], 4
        ldr r2, [r1]
        adds r0, r0, r2
        movw r3, g_h
        movt r3, g_h
        ldrsh r2, [r3]
        adds r0, r0, r2
        ldrh r2, [r3+2]
        adds r0, r0, r2
        movw r3, g_c
        movt r3, g_c
        ldrsb r2, [r3]
        adds r0, r0, r2
        ldrb r2, [r3]
        adds r0, r0, r2
        movs r2, 1
        ldrsb r2, [r3+r2]
        adds r0, r0, r2
        str r0, wb [r1+4]
        lsls r2, r0, 1
        str r2, [r1+4]
        ldrd r2, r3, [r1]
        subs r0, r3, r2
        strd r0, r0, [r1-8]
    }
    return g[0] + g[1] + g[2] + g[3];
}
