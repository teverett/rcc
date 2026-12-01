// EXPECT: 9753
// Function addresses stored by a local array initializer, a global table and a plain variable, each
// called through: the local array must hold each function's address, not its first code word.
int f1() { return 1; }
int f3() { return 3; }
int f5() { return 5; }
int f7() { return 7; }
int f9() { return 9; }
int gt[2] = { f5, f3 };
int main() {
    int loc[3] = { f9, f7, f1 };
    int fp;
    fp = &f3;
    return (loc[0])() * 1000 + (loc[1])() * 100 + (gt[0])() * 10 + (fp)() + ((loc[2])() - 1);
}
