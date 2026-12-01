// EXPECT: 7
// An asm block runs the signed and fractional multiplies the codegen never emits: muls
// (-3 * 7 = -21), mulsu (-2 signed * 200 unsigned = -400) and fmul (0x40 * 0x40 in 1.7 fixed
// point = 0x2000), each storing r1:r0 into a C global. Bit i of the result is set when product i
// matches.
int s;
int su;
int f;

int main() {
    asm {
        ldi r16, -3
        ldi r17, 7
        muls r16, r17
        sts g_s, r0
        sts g_s+1, r1
        ldi r18, -2
        ldi r19, 200
        mulsu r18, r19
        sts g_su, r0
        sts g_su+1, r1
        ldi r20, 0x40
        ldi r21, 0x40
        fmul r20, r21
        sts g_f, r0
        sts g_f+1, r1
    }
    return (s == -21) + 2 * (su == -400) + 4 * (f == 0x2000);
}
