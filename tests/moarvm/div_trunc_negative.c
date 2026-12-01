// EXPECT: 1
// C division truncates toward zero for every sign combination (MoarVM's own div_i floors).
int id(int v) { return v; }
long long idl(long long v) { return v; }

int main() {
    int a = id(-7), b = id(2), c = id(-2), d = id(7);
    if (a / b != -3) return 0;
    if (d / c != -3) return 0;
    if (a / c != 3) return 0;
    if (d / b != 3) return 0;
    if (idl(-9000000001LL) / idl(1000000000LL) != -9) return 0;
    return 1;
}
