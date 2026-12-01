// Z80 input/output group on z80-python (ports as tests/z80_sim.py defines them): IN A,(n),
// OUT (n),A, IN r,(C) and OUT (C),r for every register, INI, INIR, IND, INDR, OUTI, OTIR, OUTD,
// OTDR. One point per check.
// EXPECT: 8
unsigned char v[6];
unsigned char buf[4];
unsigned char out[3] = {5, 6, 7};

int main() {
    int ok = 0;
#if defined(__Z80__)
    asm {
        ld a, 0x5A
        out [0x10], a
        ld a, 0
        in a, [0x10]
        ld [g_v], a
        ld c, 0x11
        ld b, 0x33
        out [c], b
        in e, [c]
        ld a, e
        ld [g_v+1], a
        ld d, 1
        ld h, 2
        ld l, 3
        ld a, 4
        out [c], d
        in b, [c]
        out [c], h
        in d, [c]
        out [c], l
        in h, [c]
        out [c], a
        in l, [c]
        out [c], e
        in a, [c]
        out [c], c
        in c, [c]
        ld a, b
        add a, d
        add a, h
        add a, l
        add a, c
        ld [g_v+2], a
        ld c, 0x20
        ld b, 2
        ld hl, g_buf
        ini
        inir
        ld a, b
        ld [g_v+3], a
        ld b, 1
        ld hl, g_buf+3
        ind
        ld b, 1
        indr
        ld c, 0x21
        ld b, 1
        ld hl, g_out
        outi
        ld b, 2
        otir
        in a, [0x21]
        ld [g_v+4], a
        ld b, 1
        ld hl, g_out+2
        outd
        ld b, 1
        otdr
        in a, [0x21]
        ld [g_v+5], a
    }
#endif
    ok = ok + (v[0] == 0x5A);
    ok = ok + (v[1] == 0x33);
    ok = ok + (v[2] == 1 + 2 + 3 + 4 + 0x11);
    ok = ok + (buf[0] == 1 && buf[1] == 2);
    ok = ok + (v[3] == 0);
    ok = ok + (buf[3] == 3 && buf[2] == 4);
    ok = ok + (v[4] == 18);
    ok = ok + (v[5] == 18 + 7 + 6);
    return ok;
}
