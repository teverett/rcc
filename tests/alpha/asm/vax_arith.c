// Alpha VAX F/G arithmetic with every rounding/trap qualifier.
// Assembled through an asm block; the linked image must contain these instruction
// words in order (expected values from tests/isa/alpha.txt).
// EXPECT_WORDS: 0x54221003 0x54220003 0x54223003 0x54222003 0x54229003 0x54228003
// EXPECT_WORDS: 0x5422B003 0x5422A003 0x54221023 0x54220023 0x54223023 0x54222023
// EXPECT_WORDS: 0x54229023 0x54228023 0x5422B023 0x5422A023 0x54221043 0x54220043
// EXPECT_WORDS: 0x54223043 0x54222043 0x54229043 0x54228043 0x5422B043 0x5422A043
// EXPECT_WORDS: 0x54221063 0x54220063 0x54223063 0x54222063 0x54229063 0x54228063
// EXPECT_WORDS: 0x5422B063 0x5422A063 0x54221403 0x54220403 0x54223403 0x54222403
// EXPECT_WORDS: 0x54229403 0x54228403 0x5422B403 0x5422A403 0x54221423 0x54220423
// EXPECT_WORDS: 0x54223423 0x54222423 0x54229423 0x54228423 0x5422B423 0x5422A423
// EXPECT_WORDS: 0x54221443 0x54220443 0x54223443 0x54222443 0x54229443 0x54228443
// EXPECT_WORDS: 0x5422B443 0x5422A443 0x54221463 0x54220463 0x54223463 0x54222463
// EXPECT_WORDS: 0x54229463 0x54228463 0x5422B463 0x5422A463
int main() {
#if defined(__alpha__)
    asm {
        addf f1,f2,f3
        addf/c f1,f2,f3
        addf/u f1,f2,f3
        addf/uc f1,f2,f3
        addf/s f1,f2,f3
        addf/sc f1,f2,f3
        addf/su f1,f2,f3
        addf/suc f1,f2,f3
        subf f1,f2,f3
        subf/c f1,f2,f3
        subf/u f1,f2,f3
        subf/uc f1,f2,f3
        subf/s f1,f2,f3
        subf/sc f1,f2,f3
        subf/su f1,f2,f3
        subf/suc f1,f2,f3
        mulf f1,f2,f3
        mulf/c f1,f2,f3
        mulf/u f1,f2,f3
        mulf/uc f1,f2,f3
        mulf/s f1,f2,f3
        mulf/sc f1,f2,f3
        mulf/su f1,f2,f3
        mulf/suc f1,f2,f3
        divf f1,f2,f3
        divf/c f1,f2,f3
        divf/u f1,f2,f3
        divf/uc f1,f2,f3
        divf/s f1,f2,f3
        divf/sc f1,f2,f3
        divf/su f1,f2,f3
        divf/suc f1,f2,f3
        addg f1,f2,f3
        addg/c f1,f2,f3
        addg/u f1,f2,f3
        addg/uc f1,f2,f3
        addg/s f1,f2,f3
        addg/sc f1,f2,f3
        addg/su f1,f2,f3
        addg/suc f1,f2,f3
        subg f1,f2,f3
        subg/c f1,f2,f3
        subg/u f1,f2,f3
        subg/uc f1,f2,f3
        subg/s f1,f2,f3
        subg/sc f1,f2,f3
        subg/su f1,f2,f3
        subg/suc f1,f2,f3
        mulg f1,f2,f3
        mulg/c f1,f2,f3
        mulg/u f1,f2,f3
        mulg/uc f1,f2,f3
        mulg/s f1,f2,f3
        mulg/sc f1,f2,f3
        mulg/su f1,f2,f3
        mulg/suc f1,f2,f3
        divg f1,f2,f3
        divg/c f1,f2,f3
        divg/u f1,f2,f3
        divg/uc f1,f2,f3
        divg/s f1,f2,f3
        divg/sc f1,f2,f3
        divg/su f1,f2,f3
        divg/suc f1,f2,f3
    }
#endif
    return 0;
}
