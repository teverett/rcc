// EXPECT: 3
// Widening a negative int fills the new high word with 0xFFFF, a non-negative one with 0.
int main() {
    int i;
    long v;
    int result;
    result = 0;
    i = -2;
    v = i;
    if (v == -2) result = result + 1;
    if ((v >> 16) == -1) result = result + 1;
    i = 300;
    v = i;
    if ((v >> 16) == 0) result = result + 1;
    return result;
}
