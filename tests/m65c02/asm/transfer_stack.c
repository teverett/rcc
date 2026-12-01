// W65C02S: register transfers and the stack, including PHX/PLX/PHY/PLY.
// Assembled through an asm block; the linked image must contain these bytes in order
// (expected values from tests/isa/m65c02.txt).
// EXPECT_BYTES: 0xAA 0x8A 0xA8 0x98 0xBA 0x9A 0x48 0x68 0x08 0x28 0xDA 0xFA 0x5A 0x7A
int main() {
#if defined(__65C02__)
    asm {
        tax
        txa
        tay
        tya
        tsx
        txs
        pha
        pla
        php
        plp
        phx
        plx
        phy
        ply
    }
#endif
    return 0;
}
