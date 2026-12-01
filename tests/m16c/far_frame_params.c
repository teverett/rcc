// EXPECT: 42
// A function with a frame bigger than ENTER's 255-byte immediate, called with parameters.
int f(int a, long b) {
    char buf[300];
    int i;
    for (i = 0; i < 300; i++) buf[i] = 1;
    int s = 0;
    for (i = 0; i < 300; i++) s += buf[i];
    return s - 300 + a + (int)b;
}
int main() { return f(40, 2L); }
