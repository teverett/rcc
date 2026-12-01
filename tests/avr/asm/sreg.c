// AVR bset/bclr and every SREG flag alias.
// Assembled through an asm block; the linked image must contain these words in order
// (expected values from tests/isa/avr.txt).
// EXPECT_WORDS: 0x9408 0x9478 0x9488 0x94F8 0x9408 0x9488 0x9418 0x9498 0x9428 0x94A8 0x9438 0x94B8
// EXPECT_WORDS: 0x9448 0x94C8 0x9458 0x94D8 0x9468 0x94E8 0x9478 0x94F8
int main() {
#if defined(__AVR__)
    asm {
        bset 0
        bset 7
        bclr 0
        bclr 7
        sec
        clc
        sez
        clz
        sen
        cln
        sev
        clv
        ses
        cls
        seh
        clh
        set
        clt
        sei
        cli
    }
#endif
    return 0;
}
