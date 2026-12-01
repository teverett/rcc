// Z80 rotate/shift group on z80-python: RLCA, RLA, RRCA, RRA, RLC/RRC/RL/RR/SLA/SRA/SLL/SRL on a
// register, (HL), (IX+d) and (IY+d), RLD and RRD. One point per check.
// EXPECT: 12
unsigned char v[12];
unsigned char mem[4] = {0x81, 0x81, 0x81, 0x12};

int main() {
    int ok = 0;
#if defined(__Z80__)
    asm {
        ld a, 0x81
        rlca
        ld [g_v], a
        or a
        ld a, 0x81
        rla
        ld [g_v+1], a
        ld a, 0x81
        rrca
        ld [g_v+2], a
        scf
        ld a, 0x02
        rra
        ld [g_v+3], a
        ld b, 0x81
        rlc b
        ld a, b
        ld [g_v+4], a
        ld c, 0x01
        rrc c
        scf
        rl c
        ld a, c
        ld [g_v+5], a
        ld d, 0x80
        sra d
        or a
        rr d
        ld a, d
        ld [g_v+6], a
        ld e, 0x81
        sla e
        sll e
        ld a, e
        ld [g_v+7], a
        ld h, 0x81
        srl h
        ld a, h
        ld [g_v+8], a
        ld hl, g_mem
        rlc [hl]
        push ix
        ld ix, g_mem
        srl [ix+1]
        pop ix
        ld iy, g_mem
        sll [iy+2]
        ld a, 0x34
        ld hl, g_mem+3
        rld
        ld [g_v+9], a
        ld a, 0x34
        rrd
        ld [g_v+10], a
        ld a, [g_mem+3]
        ld [g_v+11], a
    }
#endif
    ok = ok + (v[0] == 0x03);
    ok = ok + (v[1] == 0x02);
    ok = ok + (v[2] == 0xC0);
    ok = ok + (v[3] == 0x81);
    ok = ok + (v[4] == 0x03);
    ok = ok + (v[5] == 0x01);
    ok = ok + (v[6] == 0x60);
    ok = ok + (v[7] == 0x05);
    ok = ok + (v[8] == 0x40);
    ok = ok + (mem[0] == 0x03 && mem[1] == 0x40 && mem[2] == 0x03);
    ok = ok + (v[9] == 0x31);
    ok = ok + (v[10] == 0x34 && v[11] == 0x42);
    return ok;
}
