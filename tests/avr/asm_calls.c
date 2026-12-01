// EXPECT: 3
// An asm block calls the same subroutine three ways (rcall, call, and icall through Z after
// halving its flash byte address into a word address), then leaves through ijmp past an `ori`
// that would mark a missed jump. Each call increments the counter stored in a C global.
int r;

int main() {
    r = 0;
    asm {
        clr r18
        rjmp calls_start
        calls_sub: inc r18
        ret
        calls_start: rcall calls_sub
        call calls_sub
        ldiwc r30, calls_sub
        lsr r31
        ror r30
        icall
        wdr
        nop
        ldiwc r30, calls_end
        lsr r31
        ror r30
        ijmp
        ori r18, 0x40
        calls_end: sts g_r, r18
    }
    return r;
}
