// EXPECT_EXIT: 0
// A main that falls off its end, or returns 0, exits successfully.
int g;
int main() {
    g = 5;
    if (g != 5) return 1;
}
