// EXPECT: 3
// A pointer to a global array's first element stays non-null when walked by a loop.
int table[3];

int count(int *p, int n) {
    int c = 0;
    while (p && n > 0) {
        c++;
        p++;
        n--;
    }
    return c;
}

int main() { return count(&table[0], 3); }
