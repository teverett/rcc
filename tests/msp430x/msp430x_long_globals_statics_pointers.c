// `long` globals, function-local `static`s and pointers to `long`, exercising this backend's
// own multi-word global/static layout (declareArray()/wideWordOperand()) and the `*`/`&`
// operators at wide width.
// EXPECT: 0

long g_counter = 1000000;
long g_table[3] = {10, 2000000000, -5};

long bump(void) {
    static long calls = 0;
    calls = calls + 100000;
    return calls;
}

long through_ptr(long *p) {
    *p = *p + 1L;
    return *p;
}

int main() {
    long a = bump();  // 100000
    long b = bump();  // 200000
    long c = bump();  // 300000

    g_counter = through_ptr(&g_counter);  // 1000001

    long *pt = &g_table[1];
    long d = through_ptr(pt);  // 2000000001

    long result = (a - 100000L) + (b - 200000L) + (c - 300000L) + (g_counter - 1000001L) +
                  (d - 2000000001L) + (g_table[0] - 10L) + (g_table[2] + 5L);
    return (int)result;
}
