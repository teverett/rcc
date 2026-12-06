// EXPECT: 0
// Same real gap as local_cse_bareword_while_invalidation.c's own header comment, but for cseVisit()'s
// matching `If` case instead of its `While` one: a brace-less `if` body (`if (c) i = i + 1;`, no
// braces) writing `i`, followed by a second, unrelated use of `a[i]` that must NOT reuse
// whatever `a[i]` the `if`'s own condition (or anything before it) cached - the brace-less body's
// own write has to be seen and invalidate it, the same as a braced one already correctly would.
int f(int c) {
    unsigned char a[4];
    unsigned char i;
    unsigned char before;

    a[0] = 10;
    a[1] = 20;

    i = 0;
    before = a[i];  // caches a[i] (i == 0) as a candidate, same slot+index key as below

    if (c)
        i = i + 1;  // brace-less - must still invalidate the a[i] candidate above

    if (a[i] == before) {
        return 1;  // wrong: only possible if the stale a[0] (10) got reused instead of a[1] (20)
    }
    return 0;
}

int main() {
    return f(1);
}
