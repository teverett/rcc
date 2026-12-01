// AArch64 ldur/stur family.
// Assembled through an asm block; the linked image must contain these instruction
// words in order (expected values from tests/isa/arm64.txt).
// EXPECT_WORDS: 0xF8400041 0xF8400041 0xF8500041 0xF84FF041 0xF8403041 0xF85F83E1
// EXPECT_WORDS: 0xB8400041 0xB8400041 0xB8500041 0xB84FF041 0xB8403041 0xB85F83E1
// EXPECT_WORDS: 0xF8000041 0xF8000041 0xF8100041 0xF80FF041 0xF8003041 0xF81F83E1
// EXPECT_WORDS: 0xB8000041 0xB8000041 0xB8100041 0xB80FF041 0xB8003041 0xB81F83E1
// EXPECT_WORDS: 0x38400041 0x38400041 0x38500041 0x384FF041 0x38403041 0x385F83E1
// EXPECT_WORDS: 0x38000041 0x38000041 0x38100041 0x380FF041 0x38003041 0x381F83E1
// EXPECT_WORDS: 0x78400041 0x78400041 0x78500041 0x784FF041 0x78403041 0x785F83E1
// EXPECT_WORDS: 0x78000041 0x78000041 0x78100041 0x780FF041 0x78003041 0x781F83E1
// EXPECT_WORDS: 0x38800041 0x38800041 0x38900041 0x388FF041 0x38803041 0x389F83E1
// EXPECT_WORDS: 0x38C00041 0x38C00041 0x38D00041 0x38CFF041 0x38C03041 0x38DF83E1
// EXPECT_WORDS: 0x78800041 0x78800041 0x78900041 0x788FF041 0x78803041 0x789F83E1
// EXPECT_WORDS: 0x78C00041 0x78C00041 0x78D00041 0x78CFF041 0x78C03041 0x78DF83E1
// EXPECT_WORDS: 0xB8800041 0xB8800041 0xB8900041 0xB88FF041 0xB8803041 0xB89F83E1
int main() {
#if defined(__aarch64__)
    asm {
        ldur x1, [x2]
        ldur x1, [x2+0]
        ldur x1, [x2-256]
        ldur x1, [x2+255]
        ldur x1, [x2+3]
        ldur x1, [sp-8]
        ldur w1, [x2]
        ldur w1, [x2+0]
        ldur w1, [x2-256]
        ldur w1, [x2+255]
        ldur w1, [x2+3]
        ldur w1, [sp-8]
        stur x1, [x2]
        stur x1, [x2+0]
        stur x1, [x2-256]
        stur x1, [x2+255]
        stur x1, [x2+3]
        stur x1, [sp-8]
        stur w1, [x2]
        stur w1, [x2+0]
        stur w1, [x2-256]
        stur w1, [x2+255]
        stur w1, [x2+3]
        stur w1, [sp-8]
        ldurb w1, [x2]
        ldurb w1, [x2+0]
        ldurb w1, [x2-256]
        ldurb w1, [x2+255]
        ldurb w1, [x2+3]
        ldurb w1, [sp-8]
        sturb w1, [x2]
        sturb w1, [x2+0]
        sturb w1, [x2-256]
        sturb w1, [x2+255]
        sturb w1, [x2+3]
        sturb w1, [sp-8]
        ldurh w1, [x2]
        ldurh w1, [x2+0]
        ldurh w1, [x2-256]
        ldurh w1, [x2+255]
        ldurh w1, [x2+3]
        ldurh w1, [sp-8]
        sturh w1, [x2]
        sturh w1, [x2+0]
        sturh w1, [x2-256]
        sturh w1, [x2+255]
        sturh w1, [x2+3]
        sturh w1, [sp-8]
        ldursb x1, [x2]
        ldursb x1, [x2+0]
        ldursb x1, [x2-256]
        ldursb x1, [x2+255]
        ldursb x1, [x2+3]
        ldursb x1, [sp-8]
        ldursb w1, [x2]
        ldursb w1, [x2+0]
        ldursb w1, [x2-256]
        ldursb w1, [x2+255]
        ldursb w1, [x2+3]
        ldursb w1, [sp-8]
        ldursh x1, [x2]
        ldursh x1, [x2+0]
        ldursh x1, [x2-256]
        ldursh x1, [x2+255]
        ldursh x1, [x2+3]
        ldursh x1, [sp-8]
        ldursh w1, [x2]
        ldursh w1, [x2+0]
        ldursh w1, [x2-256]
        ldursh w1, [x2+255]
        ldursh w1, [x2+3]
        ldursh w1, [sp-8]
        ldursw x1, [x2]
        ldursw x1, [x2+0]
        ldursw x1, [x2-256]
        ldursw x1, [x2+255]
        ldursw x1, [x2+3]
        ldursw x1, [sp-8]
    }
#endif
    return 0;
}
