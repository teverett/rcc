// EXPECT: 7
// Narrower regression for the same bug as narrow_local_init_before_dispatch.c, without any
// function-pointer dispatch involved at all: a `short` local's own `= 0` initializer must store
// only 2 bytes (see I386Codegen::genStmt()'s LocalDecl case / storeOperand()), not a bare 4-byte
// `mov [addr],eax` that spills past it into whatever sits just above on the stack - here,
// the caller's own saved ebp, confirmed by this still returning the right value (so ebp survives
// to find the right stack-local `marker` below) only once that store is width-correct.
static int
counter(void)
{
    short n = 0;
    while (n < 5)
        n++;
    return n;
}

int main() {
    int marker = 2;
    int c = counter();
    return c + marker;  // 5 + 2 = 7 - wrong if counter()'s own local init corrupted our ebp
}
