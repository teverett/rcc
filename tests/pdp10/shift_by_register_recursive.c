// EXPECT: 1
//
// A runtime shift count is used as the shift instruction's index register (E = 0(ACn)). Each
// recursion level shifts its own local left and back right by its depth, which must round-trip
// while nested PUSHJ/POPJ frames stack upward.
int depthShift(int n, int value) {
    int shifted;
    int back;
    if (n == 0) return value;
    shifted = value << n;
    back = shifted >> n;
    if (back != value) return -1;
    return depthShift(n - 1, value + n);
}

int main() {
    int result;
    result = depthShift(8, 3);
    if (result < 0) return 0;
    return 1;
}
