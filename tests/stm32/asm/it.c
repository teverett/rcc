// Cortex-M3 (ARMv7-M) 'it' group: it, ite, itee, iteee, iteet, itet, itete, itett, itt, itte, ittee, ittet, ittt, ittte, itttt.
// Assembled through an asm block; the linked image must contain these halfwords in order
// (expected values from tests/isa/stm32.txt).
// EXPECT_HALFWORDS: 0xBF08 0xBF00 0xBF18 0xBF00 0xBF28 0xBF00 0xBF38 0xBF00 0xBF48 0xBF00
// EXPECT_HALFWORDS: 0xBF58 0xBF00 0xBF68 0xBF00 0xBF78 0xBF00 0xBF88 0xBF00 0xBF98 0xBF00
// EXPECT_HALFWORDS: 0xBFA8 0xBF00 0xBFB8 0xBF00 0xBFC8 0xBF00 0xBFD8 0xBF00 0xBF04 0xBF00
// EXPECT_HALFWORDS: 0xBF00 0xBF1C 0xBF00 0xBF00 0xBFC4 0xBF00 0xBF00 0xBF0C 0xBF00 0xBF00
// EXPECT_HALFWORDS: 0xBF14 0xBF00 0xBF00 0xBFCC 0xBF00 0xBF00 0xBF02 0xBF00 0xBF00 0xBF00
// EXPECT_HALFWORDS: 0xBF1E 0xBF00 0xBF00 0xBF00 0xBFC2 0xBF00 0xBF00 0xBF00 0xBF06 0xBF00
// EXPECT_HALFWORDS: 0xBF00 0xBF00 0xBF1A 0xBF00 0xBF00 0xBF00 0xBFC6 0xBF00 0xBF00 0xBF00
// EXPECT_HALFWORDS: 0xBF0A 0xBF00 0xBF00 0xBF00 0xBF16 0xBF00 0xBF00 0xBF00 0xBFCA 0xBF00
// EXPECT_HALFWORDS: 0xBF00 0xBF00 0xBF0E 0xBF00 0xBF00 0xBF00 0xBF12 0xBF00 0xBF00 0xBF00
// EXPECT_HALFWORDS: 0xBFCE 0xBF00 0xBF00 0xBF00 0xBF01 0xBF00 0xBF00 0xBF00 0xBF00 0xBF1F
// EXPECT_HALFWORDS: 0xBF00 0xBF00 0xBF00 0xBF00 0xBFC1 0xBF00 0xBF00 0xBF00 0xBF00 0xBF03
// EXPECT_HALFWORDS: 0xBF00 0xBF00 0xBF00 0xBF00 0xBF1D 0xBF00 0xBF00 0xBF00 0xBF00 0xBFC3
// EXPECT_HALFWORDS: 0xBF00 0xBF00 0xBF00 0xBF00 0xBF05 0xBF00 0xBF00 0xBF00 0xBF00 0xBF1B
// EXPECT_HALFWORDS: 0xBF00 0xBF00 0xBF00 0xBF00 0xBFC5 0xBF00 0xBF00 0xBF00 0xBF00 0xBF07
// EXPECT_HALFWORDS: 0xBF00 0xBF00 0xBF00 0xBF00 0xBF19 0xBF00 0xBF00 0xBF00 0xBF00 0xBFC7
// EXPECT_HALFWORDS: 0xBF00 0xBF00 0xBF00 0xBF00 0xBF09 0xBF00 0xBF00 0xBF00 0xBF00 0xBF17
// EXPECT_HALFWORDS: 0xBF00 0xBF00 0xBF00 0xBF00 0xBFC9 0xBF00 0xBF00 0xBF00 0xBF00 0xBF0B
// EXPECT_HALFWORDS: 0xBF00 0xBF00 0xBF00 0xBF00 0xBF15 0xBF00 0xBF00 0xBF00 0xBF00 0xBFCB
// EXPECT_HALFWORDS: 0xBF00 0xBF00 0xBF00 0xBF00 0xBF0D 0xBF00 0xBF00 0xBF00 0xBF00 0xBF13
// EXPECT_HALFWORDS: 0xBF00 0xBF00 0xBF00 0xBF00 0xBFCD 0xBF00 0xBF00 0xBF00 0xBF00 0xBF0F
// EXPECT_HALFWORDS: 0xBF00 0xBF00 0xBF00 0xBF00 0xBF11 0xBF00 0xBF00 0xBF00 0xBF00 0xBFCF
// EXPECT_HALFWORDS: 0xBF00 0xBF00 0xBF00 0xBF00 0xBFE8 0xBF00 0xBFE4 0xBF00 0xBF00
int main() {
#if defined(__STM32__)
    asm {
        it eq
        nopeq
        it ne
        nopne
        it hs
        nophs
        it lo
        noplo
        it mi
        nopmi
        it pl
        noppl
        it vs
        nopvs
        it vc
        nopvc
        it hi
        nophi
        it ls
        nopls
        it ge
        nopge
        it lt
        noplt
        it gt
        nopgt
        it le
        nople
        itt eq
        nopeq
        nopeq
        itt ne
        nopne
        nopne
        itt gt
        nopgt
        nopgt
        ite eq
        nopeq
        nopne
        ite ne
        nopne
        nopeq
        ite gt
        nopgt
        nople
        ittt eq
        nopeq
        nopeq
        nopeq
        ittt ne
        nopne
        nopne
        nopne
        ittt gt
        nopgt
        nopgt
        nopgt
        itte eq
        nopeq
        nopeq
        nopne
        itte ne
        nopne
        nopne
        nopeq
        itte gt
        nopgt
        nopgt
        nople
        itet eq
        nopeq
        nopne
        nopeq
        itet ne
        nopne
        nopeq
        nopne
        itet gt
        nopgt
        nople
        nopgt
        itee eq
        nopeq
        nopne
        nopne
        itee ne
        nopne
        nopeq
        nopeq
        itee gt
        nopgt
        nople
        nople
        itttt eq
        nopeq
        nopeq
        nopeq
        nopeq
        itttt ne
        nopne
        nopne
        nopne
        nopne
        itttt gt
        nopgt
        nopgt
        nopgt
        nopgt
        ittte eq
        nopeq
        nopeq
        nopeq
        nopne
        ittte ne
        nopne
        nopne
        nopne
        nopeq
        ittte gt
        nopgt
        nopgt
        nopgt
        nople
        ittet eq
        nopeq
        nopeq
        nopne
        nopeq
        ittet ne
        nopne
        nopne
        nopeq
        nopne
        ittet gt
        nopgt
        nopgt
        nople
        nopgt
        ittee eq
        nopeq
        nopeq
        nopne
        nopne
        ittee ne
        nopne
        nopne
        nopeq
        nopeq
        ittee gt
        nopgt
        nopgt
        nople
        nople
        itett eq
        nopeq
        nopne
        nopeq
        nopeq
        itett ne
        nopne
        nopeq
        nopne
        nopne
        itett gt
        nopgt
        nople
        nopgt
        nopgt
        itete eq
        nopeq
        nopne
        nopeq
        nopne
        itete ne
        nopne
        nopeq
        nopne
        nopeq
        itete gt
        nopgt
        nople
        nopgt
        nople
        iteet eq
        nopeq
        nopne
        nopne
        nopeq
        iteet ne
        nopne
        nopeq
        nopeq
        nopne
        iteet gt
        nopgt
        nople
        nople
        nopgt
        iteee eq
        nopeq
        nopne
        nopne
        nopne
        iteee ne
        nopne
        nopeq
        nopeq
        nopeq
        iteee gt
        nopgt
        nople
        nople
        nople
        it al
        nopal
        itt al
        nopal
        nopal
    }
#endif
    return 0;
}
