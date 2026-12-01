// EXPECT: 7142
// An asm block reaches one C global through an adrp/addlo page address and another through a
// movz/movk address pair, computes with a shifted-register add and an immediate subtract, and
// stores through pre-indexed writeback and unscaled negative offsets for C to read back.
int x;
int y[2];

int main() {
    x = 5;
    y[0] = 0;
    y[1] = 0;
    asm {
        adrp x2, g_x
        addlo x2, x2, g_x
        ldr w0, [x2]
        add w0, w0, w0, lsl 3
        sub w0, w0, 3
        str w0, [x2]
        movz x3, g_y
        movk x3, g_y, lsl 16
        mov w1, 7
        str w1, wb [x3+4]
        ldr w4, [x3-4]
        add w4, w4, 1
        stur w4, [x3-4]
    }
    return x + y[0] * 100 + y[1] * 1000;
}
