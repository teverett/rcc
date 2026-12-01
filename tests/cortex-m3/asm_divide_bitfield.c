// EXPECT: 998
// An asm block divides with sdiv and takes the remainder with mls, extracts and inserts bit
// fields (ubfx/sbfx/bfc/bfi), and counts/reverses bits (clz/rbit/rev), storing each result into a
// C global array.
int r[6];

int main() {
    asm {
        movw r2, g_r
        movt r2, g_r
        movs r0, 100
        movs r1, 7
        sdiv r3, r0, r1
        mls r4, r3, r1, r0
        strd r3, r4, [r2]
        movw r0, 0xabcd
        ubfx r3, r0, 4, 8
        sbfx r4, r0, 4, 8
        bfc r0, 8, 8
        movs r1, 5
        bfi r0, r1, 12, 4
        str r3, [r2+8]
        str r4, [r2+12]
        str r0, [r2+16]
        movs r0, 1
        clz r1, r0
        rbit r0, r0
        clz r3, r0
        adds r1, r1, r3
        rev r0, r0
        add r1, r1, r0
        str r1, [r2+20]
    }
    return r[0] + r[1] * 10 + r[2] + r[3] + r[4] - 20000 + r[5];
}
