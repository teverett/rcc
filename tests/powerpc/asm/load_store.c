// Integer loads and stores: D-form d(rA), update, indexed, byte-reversed, multiple, string, reservation and external-control forms.
// Assembled through an asm block; the linked image must contain these big-endian instruction
// words in order (expected values from tests/isa/powerpc.txt).
// EXPECT_WORDS: 0x88640000 0x8BE18000 0x88007FFF 0x88A60000 0xA0640000 0xA3E18000 0xA0007FFF 0xA0A60000
// EXPECT_WORDS: 0xA8640000 0xABE18000 0xA8007FFF 0xA8A60000 0x80640000 0x83E18000 0x80007FFF 0x80A60000
// EXPECT_WORDS: 0x98640000 0x9BE18000 0x98007FFF 0x98A60000 0xB0640000 0xB3E18000 0xB0007FFF 0xB0A60000
// EXPECT_WORDS: 0x90640000 0x93E18000 0x90007FFF 0x90A60000 0x8C640008 0x8FE1FFFC 0xA4640008 0xA7E1FFFC
// EXPECT_WORDS: 0xAC640008 0xAFE1FFFC 0x84640008 0x87E1FFFC 0x9C640008 0x9FE1FFFC 0xB4640008 0xB7E1FFFC
// EXPECT_WORDS: 0x94640008 0x97E1FFFC 0x9463FFF0 0xBBA10000 0xB862FFF8 0xBFA10000 0xBC7F000C 0x7C6428AE
// EXPECT_WORDS: 0x7FE088AE 0x7C642A2E 0x7FE08A2E 0x7C642AAE 0x7FE08AAE 0x7C64282E 0x7FE0882E 0x7C6429AE
// EXPECT_WORDS: 0x7FE089AE 0x7C642B2E 0x7FE08B2E 0x7C64292E 0x7FE0892E 0x7C642E2C 0x7FE08E2C 0x7C642C2C
// EXPECT_WORDS: 0x7FE08C2C 0x7C642F2C 0x7FE08F2C 0x7C642D2C 0x7FE08D2C 0x7C642828 0x7FE08828 0x7C64292D
// EXPECT_WORDS: 0x7FE0892D 0x7C642C2A 0x7FE08C2A 0x7C6428EE 0x7FE188EE 0x7C642A6E 0x7FE18A6E 0x7C642AEE
// EXPECT_WORDS: 0x7FE18AEE 0x7C64286E 0x7FE1886E 0x7C6429EE 0x7FE189EE 0x7C642B6E 0x7FE18B6E 0x7C64296E
// EXPECT_WORDS: 0x7FE1896E 0x7C642D2A 0x7FE08D2A 0x7CA304AA 0x7CA13CAA 0x7C64FDAA 0x7FE025AA 0x7C642A6C
// EXPECT_WORDS: 0x7C642B6C
int main() {
#if defined(__POWERPC__)
    asm {
        lbz r3,0(r4)
        lbz r31,-32768(r1)
        lbz r0,32767(r0)
        lbz r5,(r6)
        lhz r3,0(r4)
        lhz r31,-32768(r1)
        lhz r0,32767(r0)
        lhz r5,(r6)
        lha r3,0(r4)
        lha r31,-32768(r1)
        lha r0,32767(r0)
        lha r5,(r6)
        lwz r3,0(r4)
        lwz r31,-32768(r1)
        lwz r0,32767(r0)
        lwz r5,(r6)
        stb r3,0(r4)
        stb r31,-32768(r1)
        stb r0,32767(r0)
        stb r5,(r6)
        sth r3,0(r4)
        sth r31,-32768(r1)
        sth r0,32767(r0)
        sth r5,(r6)
        stw r3,0(r4)
        stw r31,-32768(r1)
        stw r0,32767(r0)
        stw r5,(r6)
        lbzu r3,8(r4)
        lbzu r31,-4(r1)
        lhzu r3,8(r4)
        lhzu r31,-4(r1)
        lhau r3,8(r4)
        lhau r31,-4(r1)
        lwzu r3,8(r4)
        lwzu r31,-4(r1)
        stbu r3,8(r4)
        stbu r31,-4(r1)
        sthu r3,8(r4)
        sthu r31,-4(r1)
        stwu r3,8(r4)
        stwu r31,-4(r1)
        stwu r3,-16(r3)
        lmw r29,0(r1)
        lmw r3,-8(r2)
        stmw r29,0(r1)
        stmw r3,12(r31)
        lbzx r3,r4,r5
        lbzx r31,r0,r17
        lhzx r3,r4,r5
        lhzx r31,r0,r17
        lhax r3,r4,r5
        lhax r31,r0,r17
        lwzx r3,r4,r5
        lwzx r31,r0,r17
        stbx r3,r4,r5
        stbx r31,r0,r17
        sthx r3,r4,r5
        sthx r31,r0,r17
        stwx r3,r4,r5
        stwx r31,r0,r17
        lhbrx r3,r4,r5
        lhbrx r31,r0,r17
        lwbrx r3,r4,r5
        lwbrx r31,r0,r17
        sthbrx r3,r4,r5
        sthbrx r31,r0,r17
        stwbrx r3,r4,r5
        stwbrx r31,r0,r17
        lwarx r3,r4,r5
        lwarx r31,r0,r17
        stwcx. r3,r4,r5
        stwcx. r31,r0,r17
        lswx r3,r4,r5
        lswx r31,r0,r17
        lbzux r3,r4,r5
        lbzux r31,r1,r17
        lhzux r3,r4,r5
        lhzux r31,r1,r17
        lhaux r3,r4,r5
        lhaux r31,r1,r17
        lwzux r3,r4,r5
        lwzux r31,r1,r17
        stbux r3,r4,r5
        stbux r31,r1,r17
        sthux r3,r4,r5
        sthux r31,r1,r17
        stwux r3,r4,r5
        stwux r31,r1,r17
        stswx r3,r4,r5
        stswx r31,r0,r17
        lswi r5,r3,0
        lswi r5,r1,7
        stswi r3,r4,31
        stswi r31,r0,4
        eciwx r3,r4,r5
        ecowx r3,r4,r5
    }
#endif
    return 0;
}
