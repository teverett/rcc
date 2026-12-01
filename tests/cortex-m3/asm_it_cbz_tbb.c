// EXPECT: 91
// An asm block sums 10..1 in a subs/bne loop, selects with IT blocks (ite, itte), skips code
// with cbz/cbnz, and dispatches through a tbb byte table, storing the result into a C global.
int r;

int main() {
    r = 0;
    asm {
        movs r0, 0
        movs r1, 10
    sum_loop:
        add r0, r0, r1
        subs r1, r1, 1
        bne sum_loop
        cmp r0, 55
        ite eq
        moveq r3, 1
        movne r3, 2
        cmp r0, 100
        itte lt
        addlt r0, r0, 5
        addlt r0, r0, r3
        addge r0, r0, 1000
        movs r2, 0
        cbz r2, skip_zero
        add r0, r0, 1000
    skip_zero:
        movs r2, 1
        cbnz r2, skip_nonzero
        add r0, r0, 1000
    skip_nonzero:
        movs r2, 2
        tbb [pc+r2]
        db 2, 4, 6, 8
        adds r0, 10
        b dispatched
        adds r0, 20
        b dispatched
        adds r0, 30
        b dispatched
        adds r0, 40
        b dispatched
    dispatched:
        movw r2, g_r
        movt r2, g_r
        str r0, [r2]
    }
    return r;
}
