// EXPECT: 1
// A union's members all overlap the same storage, at byte offset 0 -
// writing through one member is visible reading back through another
// ("type punning") - unlike a struct, where each member gets its own,
// non-overlapping storage. The exact byte order (which member byte ends
// up where) is target-endianness-dependent and deliberately not
// asserted here - only that the write is visible at all, which would
// fail if a union were (incorrectly) laid out like a struct instead
// (see docs/language.md's "Unions" section).
union pun {
    int i;
    char bytes[4];
};

int main() {
    union pun p;
    int sum;

    p.i = 0;
    p.bytes[0] = 1;
    p.bytes[1] = 2;
    p.bytes[2] = 3;
    p.bytes[3] = 4;

    // A struct-like (non-overlapping) bug would leave p.i untouched at 0.
    if (p.i == 0) return 0;

    sum = p.bytes[0] + p.bytes[1] + p.bytes[2] + p.bytes[3];
    if (sum != 10) return 0;

    return 1;
}
