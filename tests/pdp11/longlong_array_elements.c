// EXPECT: 0
//
// `long long` array elements (four words each), global and local, read and written whole.
long long q[3];
int main() {
    long long loc[2];
    int i = 2;
    int r = 0;
    q[1] = 0x123456789ABLL;
    q[i] = -2;
    loc[0] = q[1];
    loc[1] = q[i] + 1;
    if (q[1] != 0x123456789ABLL) r |= 1;
    if (q[2] != -2) r |= 2;
    if (q[0] != 0) r |= 4;
    if (loc[0] != 0x123456789ABLL) r |= 8;
    if (loc[1] != -1) r |= 16;
    return r;
}
