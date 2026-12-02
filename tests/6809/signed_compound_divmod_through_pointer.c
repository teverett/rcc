// EXPECT: 3
// Signed `/=` and `%=` through a pointer and on an array element.
int cells[2];
int main() {
    int *p;
    int result;
    result = 0;
    cells[0] = -20;
    cells[1] = -21;
    p = &cells[0];
    *p /= 3;
    if (cells[0] == -6) result = result + 1;
    cells[1] %= 4;
    if (cells[1] == -1) result = result + 1;
    *p /= -6;
    if (cells[0] == 1) result = result + 1;
    return result;
}
