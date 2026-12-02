// EXPECT: 7
signed char deltas[5] = {-10, 3, -128, 127, -1};
int main() {
    int sum;
    int i;
    sum = 0;
    i = 0;
    while (i < 5) {
        sum = sum + deltas[i];
        i = i + 1;
    }
    if (sum != -9) return 1;
    if (deltas[2] != -128) return 2;
    return 7;
}
