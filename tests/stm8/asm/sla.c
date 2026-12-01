// STM8 SLA: every addressing mode in tests/isa/stm8.txt, assembled through an asm block;
// the linked image must contain these bytes in order (PM0044 opcode tables).
// EXPECT_BYTES: 0x48 0x38 0x10 0x72 0x58 0x12 0x34 0x78 0x68 0x10 0x72 0x48 0x12 0x34 0x90 0x78
// EXPECT_BYTES: 0x90 0x68 0x10 0x90 0x48 0x12 0x34 0x08 0x10 0x92 0x38 0x10 0x72 0x38 0x12 0x34
// EXPECT_BYTES: 0x92 0x68 0x10 0x72 0x68 0x12 0x34 0x91 0x68 0x10
int main() {
#if defined(__STM8__)
    asm {
            sla a
            sla $10
            sla $1234
            sla (x)
            sla ($10,x)
            sla ($1234,x)
            sla (y)
            sla ($10,y)
            sla ($1234,y)
            sla ($10,sp)
            sla [$10.w]
            sla [$1234.w]
            sla ([$10.w],x)
            sla ([$1234.w],x)
            sla ([$10.w],y)
    }
#endif
    return 0;
}
