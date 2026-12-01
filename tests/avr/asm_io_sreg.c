// EXPECT: 16704
// An asm block writes SREG through `out 0x3f` (T and C set), branches on both flags with
// brts/brcs, reads SREG back with `in` before and after clc, and restores it. The two reads
// (0x41, 0x40) end up in a C global as 0x4140; a missed branch would also set a low bit.
int r;

int main() {
    r = 0;
    asm {
        in r19, 0x3f
        clr r18
        ldi r16, 0x41
        out 0x3f, r16
        brts io_sreg_t
        ori r18, 1
        io_sreg_t: brcs io_sreg_c
        ori r18, 2
        io_sreg_c: in r17, 0x3f
        clc
        in r20, 0x3f
        out 0x3f, r19
        or r20, r18
        sts g_r, r20
        sts g_r+1, r17
    }
    return r;
}
