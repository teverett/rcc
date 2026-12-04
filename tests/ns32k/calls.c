// EXPECT: 1
//
// The calling convention: arguments pushed right to left and popped by the caller with ADJSP,
// ENTER/EXIT frames, a long long argument taking two double words, every return width, calls
// made while an operand is pending on the stack, recursion and function pointers.
long long mix(int a, long long b, int c) { return b * a + c; }
int many(int a, int b, int c, int d, int e, int f, int g, int h) {
    return a + 2 * b + 3 * c + 4 * d + 5 * e + 6 * f + 7 * g + 8 * h;
}
char ch(int v) { return v; }
unsigned char uch(int v) { return v; }
short sh(int v) { return v; }
unsigned short ush(int v) { return v; }
int fact(int n) {
    if (n <= 1) return 1;
    return n * fact(n - 1);
}
int fib(int n) { return n < 2 ? n : fib(n - 1) + fib(n - 2); }
int seven() { return 7; }
int nine() { return 9; }
int addr_of_param(int a, int b) {
    int *p;
    p = &b;
    *p = *p + a;
    return b;
}
int deep(int n) {
    int pad[16];
    pad[15] = n;
    if (n == 0) return 0;
    return deep(n - 1) + pad[15];
}

int main() {
    int f;
    int table[2];
    if (mix(2, 3000000000LL, 5) != 6000000005LL) return 0;
    if (many(1, 1, 1, 1, 1, 1, 1, 1) != 36) return 0;
    if (many(8, 7, 6, 5, 4, 3, 2, 1) != 120) return 0;
    if (ch(200) != -56 || uch(300) != 44 || sh(40000) != -25536 || ush(-1) != 65535) return 0;
    if (fact(10) != 3628800) return 0;
    if (fib(15) != 610) return 0;
    if (100 + mix(2, 7LL, 1) + seven() + 1000 != 1122) return 0;
    if (addr_of_param(40, 2) != 42) return 0;
    if (deep(200) != 20100) return 0;
    f = &seven;
    table[0] = &nine;
    table[1] = &seven;
    if ((f)() != 7 || (table[0])() + (table[1])() != 16) return 0;
    return 1;
}
