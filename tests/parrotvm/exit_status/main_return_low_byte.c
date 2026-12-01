// EXPECT_EXIT: 44
// The OS keeps only the low byte of the status (300 & 255 == 44).
int main() { return 300; }
