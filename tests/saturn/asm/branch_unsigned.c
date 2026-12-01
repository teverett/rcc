// cmp with jb, jbe, ja, jae, each taken and not taken, comparing unsigned values (0xFFFFFFFF is
// the largest, unlike the signed branches). Bits 0-3 are set when a branch is taken; bits 4-7
// are set when the opposite case falls through.
// EXPECT_BYTES: 01 02 02 00 01 01 00 00 00 02 01 01 FF FF FF FF 11 00 00 01
// EXPECT: 255
int r;
int main() {
#if defined(__SATURN__)
    asm {
        clr b
        mov a, 1
        mov c, -1
        cmp a, c
        jb t0
        goto n0
t0:
        or b, 1
n0:
        cmp c, a
        jb m0
        or b, 16
m0:
        cmp a, 1
        jbe t1
        goto n1
t1:
        or b, 2
n1:
        cmp c, 0x7FFFFFFF
        jbe m1
        or b, 32
m1:
        cmp c, 0x7FFFFFFF
        ja t2
        goto n2
t2:
        or b, 4
n2:
        cmp a, 1
        ja m2
        or b, 64
m2:
        cmp c, c
        jae t3
        goto n3
t3:
        or b, 8
n3:
        cmp a, c
        jae m3
        or b, 128
m3:
        st [G_r], b
    }
#endif
    return r;
}
