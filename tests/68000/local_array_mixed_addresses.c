// EXPECT: 1
// Function addresses in a local array initializer compare equal to the same addresses taken
// with '&', and calls through them reach the right functions.
int one() { return 1; }
int two() { return 2; }

int main() {
    int t[3] = { two, 5, one };
    int fa = &one;
    int fb = &two;
    return t[0] == fb && t[2] == fa && t[1] == 5 && (t[2])() + (t[0])() == 3;
}
