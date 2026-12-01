// EXPECT: 15
// A local pointer to a struct and a struct member that is a struct pointer each get a pointer's
// own size and alignment, so neighbouring locals and later members keep their values.
struct One { char c; };
struct Holder { char tag; struct One *p; int after; };
struct Holder h;

int main() {
    struct One one;
    struct One *lp;
    char k;
    int ok = 0;
    one.c = 9;
    lp = &one;
    k = 5;
    if (lp->c == 9) ok += 1;
    if (k == 5) ok += 2;
    h.tag = 1;
    h.p = &one;
    h.after = 1234;
    if (h.p->c == 9 && h.tag == 1) ok += 4;
    if (h.after == 1234) ok += 8;
    return ok;
}
