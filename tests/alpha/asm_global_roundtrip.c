// EXPECT: 42
// An asm block reads a C global through an ldah/lda address pair, computes with shift and
// literal-add operate instructions, and stores the result back for C to return.
int x;

int main() {
    x = 5;
    asm {
        ldah t1, g_x(zero)
        lda t1, g_x(t1)
        ldl t0, 0(t1)
        sll t0, 3, t0
        addq t0, 2, t0
        stl t0, 0(t1)
    }
    return x;
}
