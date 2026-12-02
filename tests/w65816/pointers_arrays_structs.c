// EXPECT: 1
// Pointers, arrays (including initializers), structs, globals, statics, and every addressing
// mode W65816Codegen.cpp's genIndexAddr()/genAddrOf() can produce: a global array (direct
// label+offset), a local array (frame-relative), and a plain pointer variable (indirect through
// `ptr`).
struct point {
    int x;
    int y;
};

int g_array[5] = {10, 20, 30, 40, 50};
int g_scalar = 99;
struct point g_origin;  // no brace initializer - this C subset has no struct initializer syntax

int counter() {
    static int n = 0;
    n = n + 1;
    return n;
}

int sum_array(int *a, int count) {
    int i;
    int total = 0;
    for (i = 0; i < count; i = i + 1) total = total + a[i];
    return total;
}

int main() {
    int local_array[4];
    int i;
    int *p;
    struct point pt;

    for (i = 0; i < 4; i = i + 1) local_array[i] = i * i;
    if (local_array[3] != 9) return 0;

    if (sum_array(&g_array[0], 5) != 150) return 0;
    if (sum_array(&local_array[0], 4) != 14) return 0;

    p = &g_scalar;
    *p = *p + 1;
    if (g_scalar != 100) return 0;

    p = &local_array[1];
    *p = 77;
    if (local_array[1] != 77) return 0;

    pt.x = 3;
    pt.y = 4;
    if (pt.x * pt.x + pt.y * pt.y != 25) return 0;

    g_origin.x = 1;
    g_origin.y = 2;
    if (g_origin.x + g_origin.y != 3) return 0;

    if (counter() != 1) return 0;
    if (counter() != 2) return 0;
    if (counter() != 3) return 0;

    return 1;
}
