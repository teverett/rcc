// EXPECT: 1
// Keyed access to `mem` from asm { }, with constant and register keys, reads and writes C
// globals. Each global is also used from C, so --optimize keeps all three at their addresses
// (it cannot see uses inside an asm block).
int a = 11;
int b = 31;
int c;

int main() {
#ifdef __PARROTVM__
    asm {
        set $I0, mem[1]
        set $I1, 5
        set $I2, mem[$I1]
        add $I3, $I0, $I2
        add $I1, $I1, 4
        set mem[$I1], $I3
    }
#endif
    return c == 42 && a == 11 && b == 31;
}
