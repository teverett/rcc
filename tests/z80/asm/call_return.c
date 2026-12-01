// Z80 Call/return: CALL nn CD; CALL cc,nn = 11 ccc 100; RET C9; RET cc = 11 ccc 000; RETI ED 4D; RETN ED 45; RST p = 11 ttt 111.
// Every form of the group through an asm block; the linked image must contain these bytes in order
// (expected values from tests/isa/z80.txt).
// EXPECT_BYTES: 0xCD 0x34 0x12 0xC4 0x00 0x02 0xC0 0xCC 0x01 0x02 0xC8 0xD4 0x02 0x02 0xD0 0xDC 0x03 0x02 0xD8 0xE4 0x04 0x02 0xE0 0xEC
// EXPECT_BYTES: 0x05 0x02 0xE8 0xF4 0x06 0x02 0xF0 0xFC 0x07 0x02 0xF8 0xC9 0xED 0x4D 0xED 0x45 0xC7 0xCF 0xD7 0xDF 0xE7 0xEF 0xF7 0xFF
// EXPECT_BYTES: 0xFF
int main() {
#if defined(__Z80__)
    asm {
        call 0x1234
        call nz, 512
        ret nz
        call z, 513
        ret z
        call nc, 514
        ret nc
        call c, 515
        ret c
        call po, 516
        ret po
        call pe, 517
        ret pe
        call p, 518
        ret p
        call m, 519
        ret m
        ret
        reti
        retn
        rst 0
        rst 8
        rst 16
        rst 24
        rst 32
        rst 40
        rst 48
        rst 56
        rst 0x38
    }
#endif
    return 0;
}
