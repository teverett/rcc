// A shift count of type `long`/`long long` (on an `int` or a `long`) uses its value, not whatever
// the last 16-bit result left behind: one point per check.
// EXPECT: 4
long n3 = 3;
long long n4 = 4;

int main() {
    int ok = 0;
    int a = 5;
    long b = 5;
    ok = ok + ((a << n3) == 40);
    ok = ok + ((b << n3) == 40);
    ok = ok + ((-64 >> n4) == -4);
    ok = ok + ((b << n4) == 80);
    return ok;
}
