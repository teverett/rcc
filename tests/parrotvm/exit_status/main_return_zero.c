// EXPECT_EXIT: 0
// A main that falls off its end exits successfully.
int g;
int main() {
    g = 5;
    if (g != 5) return 1;
}
