// EXPECT: 1
// Regression-shaped check for a real bug this backend's own design had to avoid: because the
// 65816 runs with a 16-bit accumulator throughout (see W65816Codegen.h), a naive `char` store
// would write two bytes and clobber whatever follows it in memory. W65816Codegen.cpp's
// storeAcByte()/loadByteToAc() narrow the accumulator to 8 bits around a single-byte access
// specifically to prevent this - this test declares two adjacent char globals and one adjacent
// char array element and checks neither write disturbs its neighbor.
char g_a = 1;
char g_b = 2;
char g_arr[3] = {10, 20, 30};

int main() {
    char *p;

    g_a = 0x7F;
    if (g_b != 2) return 0;   // writing g_a must not touch g_b right after it

    g_b = -1;
    if (g_a != 0x7F) return 0;  // and vice versa

    g_arr[1] = 99;
    if (g_arr[0] != 10) return 0;
    if (g_arr[2] != 30) return 0;

    p = &g_arr[0];
    *p = 5;
    if (g_arr[1] != 99) return 0;  // a store through a pointer must be equally narrow

    return 1;
}
