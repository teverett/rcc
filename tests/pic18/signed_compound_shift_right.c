// EXPECT: -8
// `>>=` on a negative int is an arithmetic shift.
int main() {
    int a = -64;
    a >>= 3;
    return a;
}
