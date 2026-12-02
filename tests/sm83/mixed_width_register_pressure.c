// EXPECT: 1
// Many concurrently-live values of different widths in one expression forces reuse of the
// shared scratch cells (`ac`, `_bc`, `cx`, `dx`, `ptr`, the wide `wa*`/`wb*`/`wr*`/`wret*`) -
// since none of them is ever a real callee-saved register, correctness here depends entirely on
// each one being fully consumed before the next operation reuses it (see SM83Codegen.h's own
// header comment on the memory-resident pseudo-register design shared with the Z80/8080
// backends).
int addMany(int a, int b, int c, int d, int e) { return a + b + c + d + e; }

int main() {
    char c1;
    short s1;
    int i1;
    long l1;
    int result;

    c1 = 3;
    s1 = 300;
    i1 = 7000;
    l1 = 1000000;

    result = addMany(c1, s1, i1, (int)(l1 / 100000L), c1 * 2) + (s1 % 7) * (i1 % 5) - (int)(l1 % 7L);
    return result == (3 + 300 + 7000 + 10 + 6) + (300 % 7) * (7000 % 5) - (int)(1000000L % 7L);
}
