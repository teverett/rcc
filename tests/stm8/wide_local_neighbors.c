// EXPECT: 1
// A local `long` occupies its own four bytes: writing it leaves the locals declared next to it
// intact, and writing them leaves it intact.
int main() {
    int before = 1111;
    long wide = 0;
    int after = 2222;
    char tail[2] = {3, 4};
    wide = 0x12345678;
    if (before != 1111 || after != 2222 || tail[0] != 3 || tail[1] != 4) return 0;
    before = -1;
    after = -1;
    tail[0] = -1;
    if (wide != 0x12345678) return 0;
    return 1;
}
