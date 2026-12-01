// CALL/RET and every conditional call and return, taken and not taken, on a real 8080 core: each
// taken path adds a distinct power of two to HL, so the result shows exactly which ones ran.
// Taken: CNZ(1) CZ(2) CNC(4) CC(8) CP(16) CM(32) CALL(64), each callee returning through its
// matching conditional return; not taken: the same eight with the opposite flags, worth 1024 each.
// EXPECT: 127
int r;

int main() {
#if defined(__8080__)
    asm {
        lxi h, 0
        mvi a, 1
        ora a
        cnz ccr_nz
        cz ccr_bad
        xra a
        cz ccr_z
        cnz ccr_bad
        stc
        cmc
        cnc ccr_nc
        cc ccr_bad
        stc
        cc ccr_c
        cnc ccr_bad
        mvi a, 1
        ora a
        cp ccr_p
        cm ccr_bad
        mvi a, 0x80
        ora a
        cm ccr_m
        cp ccr_bad
        call ccr_plain
        shld g_r
        jmp ccr_done
ccr_nz:
        lxi d, 1
        dad d
        mvi a, 1
        ora a
        rz
        rnz
ccr_z:
        lxi d, 2
        dad d
        xra a
        rnz
        rz
ccr_nc:
        lxi d, 4
        dad d
        stc
        cmc
        rc
        rnc
ccr_c:
        lxi d, 8
        dad d
        stc
        rnc
        rc
ccr_p:
        lxi d, 16
        dad d
        mvi a, 1
        ora a
        rm
        rp
ccr_m:
        lxi d, 32
        dad d
        mvi a, 0xff
        ora a
        rp
        rm
ccr_plain:
        lxi d, 64
        dad d
        ret
ccr_bad:
        lxi d, 1024
        dad d
        ret
ccr_done:
    }
#endif
    return r;
}
