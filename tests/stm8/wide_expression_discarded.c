// EXPECT: 1
// A discarded `long long` expression statement leaves the hardware stack balanced.
long long g = 5;
int main() {
    int i;
    int marker = 4321;
    for (i = 0; i < 2000; i++) g + 1;
    if (marker != 4321) return 0;
    if (g != 5) return 0;
    return 1;
}
