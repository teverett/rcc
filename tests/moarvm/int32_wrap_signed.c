// EXPECT: 1
// int is 32 bits on this target: arithmetic past INT_MAX wraps, and a value stored, passed
// or returned as int keeps only its low 32 bits (sign-extended), even though every MoarVM
// register is 64 bits wide.
int id(int v) { return v; }
int ret_wrapped(long long v) { return v; }

int main() {
    int x = id(2147483647);
    int y = x + 1;
    if (y != -2147483647 - 1) return 0;
    if (x * 2 != -2) return 0;
    if (ret_wrapped(4294967297LL) != 1) return 0;
    if ((1 << 31) >= 0) return 0;
    if (id(x + 1) >= 0) return 0;
    return 1;
}
