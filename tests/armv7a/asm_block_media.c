// EXPECT: 157
// An asm block loads a C array with ldmia, saves and restores registers with push/pop, and
// combines conditional execution with media instructions (ubfx, clz, rev, usat) before
// storing the result into the array's last element.
int v[4];

int main() {
    v[0] = 0x12345678;
    v[1] = 7;
    v[2] = 9;
    v[3] = 0;
    asm {
        movw r2, g_v
        movt r2, g_v
        ldmia r2, r0, r1, r3
        push r0, r1
        ubfx r0, r0, 8, 8
        cmp r1, r3
        addlt r0, r0, r3
        addge r0, r0, 100
        clz r1, r1
        add r0, r0, r1
        pop r1, r3
        rev r1, r1
        and r1, r1, 0xff
        add r0, r0, r1
        usat r1, 4, r3, lsl 2
        add r0, r0, r1
        str r0, [r2+12]
    }
    return v[3];
}
