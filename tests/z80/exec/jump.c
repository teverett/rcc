// Z80 jump group on z80-python: JP nn, JP cc,nn for all eight conditions (taken and not taken),
// JR e, JR NZ/Z/NC/C, DJNZ, JP (HL), JP (IX), JP (IY). Each taken path adds its own bit:
// 0x0FFF when all twelve hold.
// EXPECT: 4095
int r;

int main() {
#if defined(__Z80__)
    asm {
        ld hl, 0
        jp jmp_1
        ld hl, 0x7000
jmp_1:
        set 0, l
        xor a
        jp nz, jmp_bad
        jp z, jmp_2
        jp jmp_bad
jmp_2:
        set 1, l
        scf
        jp nc, jmp_bad
        jp c, jmp_3
        jp jmp_bad
jmp_3:
        set 2, l
        ld a, 0x03
        or a
        jp po, jmp_bad
        jp pe, jmp_4
        jp jmp_bad
jmp_4:
        set 3, l
        ld a, 0x80
        or a
        jp p, jmp_bad
        jp m, jmp_5
        jp jmp_bad
jmp_5:
        set 4, l
        jr jmp_6
        jp jmp_bad
jmp_6:
        set 5, l
        or a
        jr c, jmp_bad2
        jr nc, jmp_7
jmp_bad2:
        jp jmp_bad
jmp_7:
        set 6, l
        ld a, 1
        or a
        jr z, jmp_bad2
        jr nz, jmp_8
        jp jmp_bad
jmp_8:
        set 7, l
        ld b, 5
        ld a, 0
jmp_loop:
        add a, 2
        djnz jmp_loop
        cp 10
        jr nz, jmp_9
        set 0, h
jmp_9:
        push hl
        ld hl, jmp_10
        jp [hl]
jmp_10:
        pop hl
        set 1, h
        push ix
        push hl
        ld ix, jmp_11
        jp [ix]
jmp_11:
        pop hl
        pop ix
        set 2, h
        push hl
        ld iy, jmp_12
        jp [iy]
jmp_12:
        pop hl
        set 3, h
jmp_bad:
        ld [g_r], hl
    }
#endif
    return r;
}
