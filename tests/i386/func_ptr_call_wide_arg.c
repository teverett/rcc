// EXPECT: 1
// A `long` argument through a computed call - a separate push sequence
// (high dword then low dword, cdecl) from a plain `int` one on a
// backend like i386's own genCallPtr(), so it's worth its own case.
long addLong(long a, long b) { return a + b; }

int main() {
    long (*fp)(long, long);
    fp = &addLong;
    return (fp)(100000000L, 200000000L) == 300000000L;
}
