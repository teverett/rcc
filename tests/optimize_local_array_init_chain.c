// EXPECT: 7
// A global reached through a local array initializer keeps the globals its own initializer
// names alive too.
int seven = 7;
int table[1] = {seven};

int main() {
    int t[1] = {table};
    int *row = t[0];
    int *cell = row[0];
    return *cell;
}
