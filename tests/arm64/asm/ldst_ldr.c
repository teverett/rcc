// AArch64 ldr (every addressing mode).
// Assembled through an asm block; the linked image must contain these instruction
// words in order (expected values from tests/isa/arm64.txt).
// EXPECT_WORDS: 0xF9400041 0xF9400441 0xF97FFC41 0xF94043E1 0xF9400BDF 0xF85FF041
// EXPECT_WORDS: 0xF8500041 0xF8409041 0xF84FF041 0xF85F0C41 0xF84FFC41 0xF8500FE1
// EXPECT_WORDS: 0xF8408441 0xF8500441 0xF84FF7E1 0xF8636841 0xF8637841 0xF8634841
// EXPECT_WORDS: 0xF8635841 0xF863C841 0xF863DBE1 0xF863E841 0xF87FF841 0xF8636841
// EXPECT_WORDS: 0xB9400041 0xB9400441 0xB97FFC41 0xB94043E1 0xB9400BDF 0xB85FF041
// EXPECT_WORDS: 0xB8500041 0xB8405041 0xB84FF041 0xB85F0C41 0xB84FFC41 0xB8500FE1
// EXPECT_WORDS: 0xB8408441 0xB8500441 0xB84FF7E1 0xB8636841 0xB8637841 0xB8634841
// EXPECT_WORDS: 0xB8635841 0xB863C841 0xB863DBE1 0xB863E841 0xB87FF841 0xB8636841
// EXPECT_WORDS: 0x58000041 0xD503201F 0xD503201F 0x58FFFFE1 0x18000041 0xD503201F
// EXPECT_WORDS: 0xD503201F 0x18FFFFE1
int main() {
#if defined(__aarch64__)
    asm {
        ldr x1, [x2]
        ldr x1, [x2+8]
        ldr x1, [x2+32760]
        ldr x1, [sp+128]
        ldr xzr, [x30+16]
        ldr x1, [x2-1]
        ldr x1, [x2-256]
        ldr x1, [x2+9]
        ldr x1, [x2+255]
        ldr x1, wb [x2-16]
        ldr x1, wb [x2+255]
        ldr x1, wb [sp-256]
        ldr x1, [x2], 8
        ldr x1, [x2], -256
        ldr x1, [sp], 255
        ldr x1, [x2+x3]
        ldr x1, [x2+x3 lsl 3]
        ldr x1, [x2+w3 uxtw]
        ldr x1, [x2+w3 uxtw 3]
        ldr x1, [x2+w3 sxtw]
        ldr x1, [sp+w3 sxtw 3]
        ldr x1, [x2+x3 sxtx]
        ldr x1, [x2+xzr sxtx 3]
        ldr x1, [x2+x3 lsl 0]
        ldr w1, [x2]
        ldr w1, [x2+4]
        ldr w1, [x2+16380]
        ldr w1, [sp+64]
        ldr wzr, [x30+8]
        ldr w1, [x2-1]
        ldr w1, [x2-256]
        ldr w1, [x2+5]
        ldr w1, [x2+255]
        ldr w1, wb [x2-16]
        ldr w1, wb [x2+255]
        ldr w1, wb [sp-256]
        ldr w1, [x2], 8
        ldr w1, [x2], -256
        ldr w1, [sp], 255
        ldr w1, [x2+x3]
        ldr w1, [x2+x3 lsl 2]
        ldr w1, [x2+w3 uxtw]
        ldr w1, [x2+w3 uxtw 2]
        ldr w1, [x2+w3 sxtw]
        ldr w1, [sp+w3 sxtw 2]
        ldr w1, [x2+x3 sxtx]
        ldr w1, [x2+xzr sxtx 2]
        ldr w1, [x2+x3 lsl 0]
        ldr x1, T48
        nop
        T48:
        T49:
        nop
        ldr x1, T49
        ldr w1, T50
        nop
        T50:
        T51:
        nop
        ldr w1, T51
    }
#endif
    return 0;
}
