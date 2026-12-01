// EXPECT: 166
// An asm block sums 10..1 in a subs/b.ne loop, tests a bit with tbz, selects with csel,
// chains a conditional compare into cset, calls a local routine through adr/blr, and stores
// the result into a C global.
int r;

int main() {
    r = 0;
    asm {
        mov w0, 0
        mov w1, 10
    sum_loop:
        add w0, w0, w1
        subs w1, w1, 1
        b.ne sum_loop
        tbz w0, 0, sum_even
        add w0, w0, 100
    sum_even:
        cmp w0, 150
        csel w5, w0, wzr, gt
        mov w8, 155
        ccmp w5, w8, 0, gt
        cset w6, eq
        cbz w6, sum_bad
        add w0, w5, w6
        adr x7, add_ten
        blr x7
        b sum_done
    add_ten:
        add w0, w0, 10
        ret
    sum_bad:
        mov w0, 0
    sum_done:
        movz x2, g_r
        movk x2, g_r, lsl 16
        str w0, [x2]
    }
    return r;
}
