// EXPECT: 42
// Conditions whose taken path is more than a Jcnd's 128 bytes away.
int g;
int main() {
    int i;
    for (i = 0; i < 3; i++) {
        if (i == 7) {
            g = g + 1; g = g + 2; g = g + 3; g = g + 4; g = g + 5; g = g + 6; g = g + 7;
            g = g + 1; g = g + 2; g = g + 3; g = g + 4; g = g + 5; g = g + 6; g = g + 7;
            g = g + 1; g = g + 2; g = g + 3; g = g + 4; g = g + 5; g = g + 6; g = g + 7;
            g = g + 1; g = g + 2; g = g + 3; g = g + 4; g = g + 5; g = g + 6; g = g + 7;
        }
        g = g + 14;
    }
    return g;
}
