// EXPECT: 1
// Stores and compound assignments through p[i] on a plain-int address land in the pointed-to
// array, and leave p itself unchanged.
int arr[3];

int main() {
    int p = &arr[0];
    int before = p;
    p[1] = 20;
    p[2] = 5;
    p[2] += 25;
    if (arr[1] != 20 || arr[2] != 30) return 0;
    if (p != before) return 0;
    return 1;
}
