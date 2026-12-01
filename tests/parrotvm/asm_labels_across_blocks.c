// EXPECT: 7
// A label defined in one asm { } block can be branched to from another block in the same
// function.
int r;

int main() {
#ifdef __PARROTVM__
    asm {
        set $I0, 7
        branch skip
    }
    r = 99;
    asm {
    skip:
        set mem[1], $I0
    }
#endif
    return r;
}
