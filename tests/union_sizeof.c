// EXPECT: 1
// sizeof a union is its widest member's own size, never the sum of every
// member's (that's a struct's own layout - see StructLayout.cpp's
// computeStructLayout() vs computeUnionLayout()). Compared relatively,
// not against a hardcoded width, since char/int's own storage-unit sizes
// vary by target (see tests/test_sizeof_pointer.c's own comment on the
// same point).
union pun {
    int i;
    char bytes[4];
};

int main() {
    if (sizeof(union pun) < sizeof(int)) return 0;
    if (sizeof(union pun) < 4 * sizeof(char)) return 0;
    // Strictly less than the sum - a struct with the same two members
    // would need at least that much (every member its own, non-
    // overlapping storage, possibly plus padding).
    if (sizeof(union pun) >= sizeof(int) + 4 * sizeof(char)) return 0;
    return 1;
}
