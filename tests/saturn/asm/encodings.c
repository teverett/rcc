// Every mnemonic's encoding through an asm block, with numeric branch targets and absolute
// addresses so the bytes are fixed. The block is jumped over, never executed (the other files
// in this directory execute each instruction); main's result shows the jump was taken.
// EXPECT_BYTES: 00 14 01 03 07 04
// EXPECT_BYTES: 08 02 09 01 0D 00 20 03
// EXPECT_BYTES: 21 04 22 01 02 03 00 04 05 04 01 00 01 00 00
// EXPECT_BYTES: 06 00 00 02 0A 01 01 FF 00 00 00 0B 02 00 00 0C 03 01 FF FF FF FF
// EXPECT_BYTES: 0E 00 01 01 00 00 00 0F 01 00 02 10 04 01 1F 00 00 00 11 02 01 00 00 00 00
// EXPECT_BYTES: 12 00 10 00 00 13 00 20 00 00 15 00 30 00 00 16 04 30 00 00
// EXPECT_BYTES: 17 08 30 00 00 18 0C 30 00 00 19 10 30 00 00 1A 14 30 00 00
// EXPECT_BYTES: 1B 18 30 00 00 1C 1C 30 00 00 1D 20 30 00 00 1E 24 30 00 00
// EXPECT_BYTES: 1F 00 04 1F 01 FF FF FF 7F 03 00 FF 00 40 00 00 23 01 03 03 00 00 00
// EXPECT_BYTES: 25 02 04 FE FF FF FF 04 FF 00 40 00 00 00 03 24 00 01 00 00 00 00 01 26 02 02 00 00 00 01 34 12 00 00
// EXPECT: 5
int r;
int main() {
#if defined(__SATURN__)
    asm {
        goto skip
        halt
        rtn
        clr d0
        inc d1
        dec b
        neg c
        not a
        pop d0
        jmpr d1
        gosbvlr c
        mov d0, d1
        add d1, 0x100
        sub a, b
        and c, 0xFF
        or b, a
        xor d0, -1
        shl a, 1
        shr c, b
        sar d1, 31
        cmp b, 0
        goto 0x1000
        gosbvl 0x2000
        je 0x3000
        jne 0x3004
        jl 0x3008
        jle 0x300C
        jg 0x3010
        jge 0x3014
        jb 0x3018
        jbe 0x301C
        ja 0x3020
        jae 0x3024
        push d1
        push 0x7FFFFFFF
        ld a, [0x4000]
        ldb c, [d0+3]
        ldh b, [d1-2]
        st [0x4000], d0
        stb [a+1], c
        sth [2+b], 0x1234
skip:
        st [G_r], 5
    }
#endif
    return r;
}
