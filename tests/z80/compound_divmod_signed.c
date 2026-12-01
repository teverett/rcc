// `/=` and `%=` on signed values truncate toward zero, like `/` and `%`: each check that holds adds
// one point.
// EXPECT: 6
int g = -7;

int main() {
    int ok = 0;
    int i = -7;
    char c = -9;
    i /= 2;
    ok = ok + (i == -3);
    i = -7;
    i %= 2;
    ok = ok + (i == -1);
    i = 7;
    i /= -2;
    ok = ok + (i == -3);
    c /= 2;
    ok = ok + (c == -4);
    g %= -4;
    ok = ok + (g == -3);
    g = -100;
    g /= -7;
    ok = ok + (g == 14);
    return ok;
}
