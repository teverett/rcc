// EXPECT: 1
// Parameters are read from their own frame slots: the first argument sits just above the saved
// frame pointer (the return address is on the hardware stack, not in the frame), and a `char`
// argument's byte is the low half of the word its caller pushed.
int pick(int a, int b, int c) { return a * 100 + b * 10 + c; }
int mixed(char c, int i, char d) { return c * 1000 + i * 10 + d; }
int main() {
    if (pick(1, 2, 3) != 123) return 0;
    if (pick(7, 0, 9) != 709) return 0;
    if (mixed(4, 56, 7) != 4567) return 0;
    if (mixed(-1, 1, -2) != -992) return 0;
    return 1;
}
