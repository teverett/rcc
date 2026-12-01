// EXPECT: 138
// An asm block sets and clears SREG flags (sec/clc/set/clt, plus arithmetic that sets N, V and
// H) and branches on them with brcs/brts/brbs/brmi/brvs/brhs/brlt; each untaken branch falls
// into an `ori` that records it, so only the expected fall-throughs reach the C global.
int r;

int main() {
    r = 0;
    asm {
        clr r18
        sec
        brcs sreg_t1
        ori r18, 1
        sreg_t1: clc
        brcs sreg_t2
        ori r18, 2
        sreg_t2: set
        brts sreg_t3
        ori r18, 4
        sreg_t3: clt
        brbs 6, sreg_t4
        ori r18, 8
        sreg_t4: ldi r16, 0x80
        tst r16
        brmi sreg_t5
        ori r18, 16
        sreg_t5: ldi r16, 0x7f
        inc r16
        brvs sreg_t6
        ori r18, 32
        sreg_t6: ldi r16, 0x0f
        ldi r17, 1
        add r16, r17
        brhs sreg_t7
        ori r18, 64
        sreg_t7: ldi r16, -1
        cpi r16, 1
        brlt sreg_t8
        ori r18, 128
        sreg_t8: cpi r16, 1
        brlo sreg_t9
        ori r18, 128
        sreg_t9: sts g_r, r18
    }
    return r;
}
