// EXPECT: 7
//
// 64-bit multiply, divide and shift in an object without main reach the one shared runtime
// copy in the linker's entry object.
long long scale(long long v, int by);
long long split(long long v, long long d);
long long lift(long long v);
int main() {
    int r = 0;
    if (scale(0x100000001LL, 3) == 0x300000003LL) r |= 1;
    if (split(-0x300000003LL, 3) == -0x100000001LL) r |= 2;
    if (lift(5) == 0x500000000LL) r |= 4;
    return r;
}
