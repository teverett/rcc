// EXPECT_EXIT: 42
// main's return value is moar's process exit status.
int twice(int v) { return v * 2; }
int main() { return twice(21); }
