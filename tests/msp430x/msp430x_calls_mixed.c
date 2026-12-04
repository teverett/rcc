// Mixed-width argument lists and return values through real CALL/RET, exercising this
// backend's own register-and-stack calling convention (see Msp430xCodegen.h's own comment).
// EXPECT: 0

int add_ic(int a, char b, int c) { return a + b + c; }
long mix_lc(long a, char b, int c) { return a + b + c; }
char narrow(int a, int b) { return (char)(a + b); }
int sum5(int a, int b, int c, int d, int e) { return a + b + c + d + e; }

int main() {
    int r1 = add_ic(1000, (char)2, 3);       // 1005
    long r2 = mix_lc(100000L, (char)5, 7);   // 100112
    char r3 = narrow(300, 20);               // (char)320 = 64
    int r4 = sum5(1, 2, 3, 4, 5);            // 15

    long total = (r1 - 1005) + (r2 - 100112L) + (r3 - 64) + (r4 - 15);
    return (int)total;
}
