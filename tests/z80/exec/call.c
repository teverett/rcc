// Z80 call/return group on z80-python: CALL nn, CALL cc,nn (taken and not taken), RET, RET cc
// for all eight conditions, RETI, RETN, and RST to every restart address (each vector gets an
// INC B / RET planted in RAM first). One point per check.
// EXPECT: 7
unsigned char v[7];

int main() {
    int ok = 0;
#if defined(__Z80__)
    asm {
        ld b, 0
        call cal_inc
        call cal_inc
        ld a, b
        ld [g_v], a
        xor a
        call nz, cal_inc
        call z, cal_inc
        call c, cal_inc
        call nc, cal_inc
        call po, cal_inc
        call pe, cal_inc
        call p, cal_inc
        call m, cal_inc
        ld a, b
        ld [g_v+1], a
        ld b, 0
        xor a
        call cal_retcc
        ld a, b
        ld [g_v+2], a
        call cal_reti
        call cal_retn
        ld a, b
        ld [g_v+3], a
        ld a, 0x04
        ld [0x00], a
        ld [0x08], a
        ld [0x10], a
        ld [0x18], a
        ld [0x20], a
        ld [0x28], a
        ld [0x30], a
        ld [0x38], a
        ld a, 0xC9
        ld [0x01], a
        ld [0x09], a
        ld [0x11], a
        ld [0x19], a
        ld [0x21], a
        ld [0x29], a
        ld [0x31], a
        ld [0x39], a
        ld b, 0
        rst 0x00
        rst 0x08
        rst 0x10
        rst 0x18
        rst 0x20
        rst 0x28
        rst 0x30
        rst 0x38
        ld a, b
        ld [g_v+4], a
        scf
        call cal_carry
        ld [g_v+5], a
        ld a, 0x80
        or a
        call cal_sign
        ld [g_v+6], a
        jp cal_end
cal_inc:
        inc b
        ret
cal_retcc:
        ret nz
        inc b
        scf
        ret nc
        inc b
        ret c
        ld b, 0x70
        ret
cal_reti:
        inc b
        reti
cal_retn:
        inc b
        retn
cal_carry:
        ld a, 1
        ret c
        ld a, 0
        ret
cal_sign:
        ld a, 0
        ret p
        ld a, 0x03
        or a
        ld a, 1
        ret pe
        ld a, 2
        ret po
        ld a, 3
        ret
cal_end:
        nop
    }
#endif
    ok = ok + (v[0] == 2);
    ok = ok + (v[1] == 6);
    ok = ok + (v[2] == 2);
    ok = ok + (v[3] == 4);
    ok = ok + (v[4] == 8);
    ok = ok + (v[5] == 1);
    ok = ok + (v[6] == 1);
    return ok;
}
