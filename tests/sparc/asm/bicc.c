// Every Bicc condition (with the manual's synonyms and rcc's beq/blt/bgt/bltu/bgtu), forward, backward and annulled.
// Assembled through an asm block; the linked image must contain these big-endian
// instruction words in order (expected values from tests/isa/sparc.txt).
// EXPECT_WORDS: 0x10800002 0x01000000 0x01000000 0x10bfffff 0x01000000 0x30800002
// EXPECT_WORDS: 0x01000000 0x00800002 0x01000000 0x01000000 0x00bfffff 0x01000000
// EXPECT_WORDS: 0x20800002 0x01000000 0x12800002 0x01000000 0x01000000 0x12bfffff
// EXPECT_WORDS: 0x01000000 0x32800002 0x01000000 0x12800002 0x01000000 0x01000000
// EXPECT_WORDS: 0x12bfffff 0x01000000 0x32800002 0x01000000 0x02800002 0x01000000
// EXPECT_WORDS: 0x01000000 0x02bfffff 0x01000000 0x22800002 0x01000000 0x02800002
// EXPECT_WORDS: 0x01000000 0x01000000 0x02bfffff 0x01000000 0x22800002 0x01000000
// EXPECT_WORDS: 0x14800002 0x01000000 0x01000000 0x14bfffff 0x01000000 0x34800002
// EXPECT_WORDS: 0x01000000 0x04800002 0x01000000 0x01000000 0x04bfffff 0x01000000
// EXPECT_WORDS: 0x24800002 0x01000000 0x16800002 0x01000000 0x01000000 0x16bfffff
// EXPECT_WORDS: 0x01000000 0x36800002 0x01000000 0x06800002 0x01000000 0x01000000
// EXPECT_WORDS: 0x06bfffff 0x01000000 0x26800002 0x01000000 0x18800002 0x01000000
// EXPECT_WORDS: 0x01000000 0x18bfffff 0x01000000 0x38800002 0x01000000 0x08800002
// EXPECT_WORDS: 0x01000000 0x01000000 0x08bfffff 0x01000000 0x28800002 0x01000000
// EXPECT_WORDS: 0x1a800002 0x01000000 0x01000000 0x1abfffff 0x01000000 0x3a800002
// EXPECT_WORDS: 0x01000000 0x1a800002 0x01000000 0x01000000 0x1abfffff 0x01000000
// EXPECT_WORDS: 0x3a800002 0x01000000 0x0a800002 0x01000000 0x01000000 0x0abfffff
// EXPECT_WORDS: 0x01000000 0x2a800002 0x01000000 0x0a800002 0x01000000 0x01000000
// EXPECT_WORDS: 0x0abfffff 0x01000000 0x2a800002 0x01000000 0x1c800002 0x01000000
// EXPECT_WORDS: 0x01000000 0x1cbfffff 0x01000000 0x3c800002 0x01000000 0x0c800002
// EXPECT_WORDS: 0x01000000 0x01000000 0x0cbfffff 0x01000000 0x2c800002 0x01000000
// EXPECT_WORDS: 0x1e800002 0x01000000 0x01000000 0x1ebfffff 0x01000000 0x3e800002
// EXPECT_WORDS: 0x01000000 0x0e800002 0x01000000 0x01000000 0x0ebfffff 0x01000000
// EXPECT_WORDS: 0x2e800002 0x01000000 0x10800002 0x01000000 0x01000000 0x10bfffff
// EXPECT_WORDS: 0x01000000 0x30800002 0x01000000 0x02800002 0x01000000 0x01000000
// EXPECT_WORDS: 0x02bfffff 0x01000000 0x22800002 0x01000000 0x06800002 0x01000000
// EXPECT_WORDS: 0x01000000 0x06bfffff 0x01000000 0x26800002 0x01000000 0x14800002
// EXPECT_WORDS: 0x01000000 0x01000000 0x14bfffff 0x01000000 0x34800002 0x01000000
// EXPECT_WORDS: 0x0a800002 0x01000000 0x01000000 0x0abfffff 0x01000000 0x2a800002
// EXPECT_WORDS: 0x01000000 0x18800002 0x01000000 0x01000000 0x18bfffff 0x01000000
// EXPECT_WORDS: 0x38800002 0x01000000
int main() {
#if defined(__SPARC__)
    asm {
        ba bic_1
        nop
    bic_1:
    bic_2:
        nop
        ba bic_2
        nop
        ba,a bic_3
        nop
    bic_3:
        bn bic_4
        nop
    bic_4:
    bic_5:
        nop
        bn bic_5
        nop
        bn,a bic_6
        nop
    bic_6:
        bne bic_7
        nop
    bic_7:
    bic_8:
        nop
        bne bic_8
        nop
        bne,a bic_9
        nop
    bic_9:
        bnz bic_10
        nop
    bic_10:
    bic_11:
        nop
        bnz bic_11
        nop
        bnz,a bic_12
        nop
    bic_12:
        be bic_13
        nop
    bic_13:
    bic_14:
        nop
        be bic_14
        nop
        be,a bic_15
        nop
    bic_15:
        bz bic_16
        nop
    bic_16:
    bic_17:
        nop
        bz bic_17
        nop
        bz,a bic_18
        nop
    bic_18:
        bg bic_19
        nop
    bic_19:
    bic_20:
        nop
        bg bic_20
        nop
        bg,a bic_21
        nop
    bic_21:
        ble bic_22
        nop
    bic_22:
    bic_23:
        nop
        ble bic_23
        nop
        ble,a bic_24
        nop
    bic_24:
        bge bic_25
        nop
    bic_25:
    bic_26:
        nop
        bge bic_26
        nop
        bge,a bic_27
        nop
    bic_27:
        bl bic_28
        nop
    bic_28:
    bic_29:
        nop
        bl bic_29
        nop
        bl,a bic_30
        nop
    bic_30:
        bgu bic_31
        nop
    bic_31:
    bic_32:
        nop
        bgu bic_32
        nop
        bgu,a bic_33
        nop
    bic_33:
        bleu bic_34
        nop
    bic_34:
    bic_35:
        nop
        bleu bic_35
        nop
        bleu,a bic_36
        nop
    bic_36:
        bcc bic_37
        nop
    bic_37:
    bic_38:
        nop
        bcc bic_38
        nop
        bcc,a bic_39
        nop
    bic_39:
        bgeu bic_40
        nop
    bic_40:
    bic_41:
        nop
        bgeu bic_41
        nop
        bgeu,a bic_42
        nop
    bic_42:
        bcs bic_43
        nop
    bic_43:
    bic_44:
        nop
        bcs bic_44
        nop
        bcs,a bic_45
        nop
    bic_45:
        blu bic_46
        nop
    bic_46:
    bic_47:
        nop
        blu bic_47
        nop
        blu,a bic_48
        nop
    bic_48:
        bpos bic_49
        nop
    bic_49:
    bic_50:
        nop
        bpos bic_50
        nop
        bpos,a bic_51
        nop
    bic_51:
        bneg bic_52
        nop
    bic_52:
    bic_53:
        nop
        bneg bic_53
        nop
        bneg,a bic_54
        nop
    bic_54:
        bvc bic_55
        nop
    bic_55:
    bic_56:
        nop
        bvc bic_56
        nop
        bvc,a bic_57
        nop
    bic_57:
        bvs bic_58
        nop
    bic_58:
    bic_59:
        nop
        bvs bic_59
        nop
        bvs,a bic_60
        nop
    bic_60:
        b bic_61
        nop
    bic_61:
    bic_62:
        nop
        b bic_62
        nop
        b,a bic_63
        nop
    bic_63:
        beq bic_64
        nop
    bic_64:
    bic_65:
        nop
        beq bic_65
        nop
        beq,a bic_66
        nop
    bic_66:
        blt bic_67
        nop
    bic_67:
    bic_68:
        nop
        blt bic_68
        nop
        blt,a bic_69
        nop
    bic_69:
        bgt bic_70
        nop
    bic_70:
    bic_71:
        nop
        bgt bic_71
        nop
        bgt,a bic_72
        nop
    bic_72:
        bltu bic_73
        nop
    bic_73:
    bic_74:
        nop
        bltu bic_74
        nop
        bltu,a bic_75
        nop
    bic_75:
        bgtu bic_76
        nop
    bic_76:
    bic_77:
        nop
        bgtu bic_77
        nop
        bgtu,a bic_78
        nop
    bic_78:
    }
#endif
    return 0;
}
