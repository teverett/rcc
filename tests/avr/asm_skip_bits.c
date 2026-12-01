// EXPECT: 24
// An asm block exercises swap, bst/bld and the skip instructions: sbrs/sbrc skip on a register
// bit, and cpse skips a whole two-word lds when its operands are equal. The bits that survive
// end up in a C global.
int r;
char q = 127;

int main() {
    r = 0;
    asm {
        ldi r16, 0x5A
        swap r16
        bst r16, 0
        clr r17
        bld r17, 3
        sbrs r16, 1
        ori r17, 0x10
        sbrc r16, 1
        ori r17, 0x20
        ldi r18, 5
        ldi r19, 5
        cpse r18, r19
        lds r17, g_q
        sts g_r, r17
    }
    return r;
}
