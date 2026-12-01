// EXPECT: 42
// An asm block reads a C global through a movw/movt address pair, computes with a shifted
// operand2 and an immediate add, and stores the result back for C to return.
int x;

int main() {
    x = 5;
    asm {
        movw r2, g_x
        movt r2, g_x
        ldr r0, [r2]
        mov r0, r0, lsl 3
        add r0, r0, 2
        str r0, [r2]
    }
    return x;
}
