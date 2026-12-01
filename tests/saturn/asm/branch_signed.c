// cmp with je, jne, jl, jle, jg, jge, each taken and not taken, comparing signed values (a
// negative number is below a positive one). Bits 0-5 are set when a branch is taken; bits 6-11
// are set when the opposite case falls through.
// EXPECT_BYTES: 01 02 02 00 01 05 00 00 00 11 00 01 05 00 00 00
// EXPECT_BYTES: 02 01 01 FD FF FF FF 11 01 01 04 00 00 00
// EXPECT_BYTES: 02 00 01 00 00 00 00 11 00 01 FF FF FF FF
// EXPECT: 4095
int r;
int main() {
#if defined(__SATURN__)
    asm {
        clr b
        mov a, 5
        cmp a, 5
        je t0
        goto n0
t0:
        or b, 1
n0:
        cmp a, 6
        je m0
        or b, 64
m0:
        mov c, -3
        cmp c, 4
        jne t1
        goto n1
t1:
        or b, 2
n1:
        cmp c, -3
        jne m1
        or b, 128
m1:
        cmp c, 4
        jl t2
        goto n2
t2:
        or b, 4
n2:
        cmp a, c
        jl m2
        or b, 256
m2:
        cmp a, 5
        jle t3
        goto n3
t3:
        or b, 8
n3:
        cmp a, -5
        jle m3
        or b, 512
m3:
        mov a, 0
        cmp a, -1
        jg t4
        goto n4
t4:
        or b, 16
n4:
        cmp a, 0
        jg m4
        or b, 1024
m4:
        cmp a, 0
        jge t5
        goto n5
t5:
        or b, 32
n5:
        cmp a, 1
        jge m5
        or b, 2048
m5:
        st [G_r], b
    }
#endif
    return r;
}
