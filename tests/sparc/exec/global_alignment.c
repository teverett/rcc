// EXPECT: 63
// Globals of mixed widths placed back to back: each halfword and word global (and array)
// must start on its own natural boundary, or SPARC traps the access.
char c1 = 1;
int i1 = 100000;
char c2 = 2;
short s1 = -300;
char cs[3] = { 3, 4, 5 };
int ia[2] = { 7, 8 };
char c3 = 9;
long long w = 4886718345;
struct S { char a; int b; };
char c4 = 6;
struct S st;
int main() {
    int ok = 0;
    if (i1 == 100000 && c1 == 1) ok += 1;
    if (s1 == -300 && c2 == 2) ok += 2;
    if (ia[0] + ia[1] == 15 && cs[2] == 5) ok += 4;
    if (w == 0x123456789LL && c3 == 9) ok += 8;
    st.b = 70000;
    if (st.b == 70000 && c4 == 6) ok += 16;
    ia[1] = c1 + c2 + c3;
    if (ia[1] == 12) ok += 32;
    return ok;
}
