// EXPECT: 4207
// A local array initialized with function names holds each function's address (an immediate),
// not the code word stored at it.
int f() { return 42; }
int g() { return 7; }

int main() {
    int t[2] = { f, g };
    return (t[0])() * 100 + (t[1])();
}
