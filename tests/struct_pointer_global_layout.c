// EXPECT: 7
// A global pointer to a struct is laid out as a pointer, not as the struct it points to: storing
// through either pointer must not overwrite the global declared right after it.
struct One { char c; };
struct One *gp;
int gafter = 7;
struct One *gp2;
char gtail = 3;
struct One target;

int main() {
    int ok = 0;
    target.c = 9;
    gp = &target;
    gp2 = &target;
    if (gp->c == 9 && gp2->c == 9) ok += 1;
    if (gafter == 7) ok += 2;
    if (gtail == 3) ok += 4;
    return ok;
}
